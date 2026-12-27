// Offline local-identity and scheduler IOS services opened during Mario Kart Wii boot:
//   /dev/net/kd/time     (universal time sync against host clock)
//   /dev/net/kd/request  (NWC24 scheduler probes and local user ID)
//   /dev/net/ncd/manage  (reports offline / link disconnected)
//
// Command numbers and reply shapes follow WiiBrew and WiiCompiled's network_config.cpp.
// Online play (/dev/net/ip/top, /dev/net/ssl) stays unserved so games remain cleanly offline.
#include "kernel.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <vector>

namespace starlet::ios {
namespace {

void write_be64(std::uint32_t physical, std::uint64_t value) {
    const std::uint8_t b[8] = {
        std::uint8_t(value >> 56), std::uint8_t(value >> 48), std::uint8_t(value >> 40), std::uint8_t(value >> 32),
        std::uint8_t(value >> 24), std::uint8_t(value >> 16), std::uint8_t(value >> 8),  std::uint8_t(value),
    };
    write_guest(physical, b, 8);
}

void write_be32(std::uint32_t physical, std::uint32_t value) {
    const std::uint8_t b[4] = {
        std::uint8_t(value >> 24), std::uint8_t(value >> 16), std::uint8_t(value >> 8), std::uint8_t(value),
    };
    write_guest(physical, b, 4);
}

std::uint64_t read_be64(std::uint32_t physical) {
    const std::uint8_t* p = bytes(physical, 8);
    if (!p) return 0;
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v = (v << 8) | p[i];
    return v;
}

void zero_guest(std::uint32_t physical, std::uint32_t size) {
    if (!physical || !size) return;
    std::vector<std::uint8_t> zeros(size, 0);
    write_guest(physical, zeros.data(), size);
}

void write_ret(std::uint32_t addr, std::uint32_t len, std::int32_t value) {
    if (addr && len >= 4) write_be32(addr, static_cast<std::uint32_t>(value));
}

void write_vec_ret(const std::vector<Vec>& out, std::size_t idx, std::int32_t value) {
    if (idx < out.size() && out[idx].address && out[idx].size >= 4)
        write_be32(out[idx].address, static_cast<std::uint32_t>(value));
}

// /dev/net/kd/time state.
std::int64_t utc_diff = 0;
std::uint64_t rtc_counter = 0;

std::uint64_t adjusted_utc() {
    const std::int64_t now = static_cast<std::int64_t>(std::time(nullptr));
    return static_cast<std::uint64_t>(now + utc_diff);
}

// /dev/net/kd/request try-suspend state machine matching MKW's boot probe sequence.
enum class SuspendPhase { Boot, PostResumeProbe, Ready };
SuspendPhase suspend_phase = SuspendPhase::Boot;
bool boot_probe_seen = false;

Result handle_kd_time(std::uint32_t cmd, std::uint32_t in_buf, std::uint32_t in_len, std::uint32_t out_buf,
                      std::uint32_t out_len) {
    constexpr std::uint32_t kGetUniversalTime = 0x14;
    constexpr std::uint32_t kSetUniversalTime = 0x15;
    constexpr std::uint32_t kUnimplemented = 0x16;
    constexpr std::uint32_t kSetRtcCounter = 0x17;
    constexpr std::uint32_t kGetTimeDiff = 0x18;

    std::int32_t rc = kOk;
    switch (cmd) {
    case kGetUniversalTime:
        if (out_buf && out_len >= 0x0C) write_be64(out_buf + 4, adjusted_utc());
        break;
    case kSetUniversalTime:
        if (in_buf && in_len >= 8)
            utc_diff = static_cast<std::int64_t>(read_be64(in_buf)) - static_cast<std::int64_t>(std::time(nullptr));
        break;
    case kSetRtcCounter:
        if (in_buf && in_len >= 4) rtc_counter = load32(in_buf);
        break;
    case kGetTimeDiff:
        if (out_buf && out_len >= 0x0C) write_be64(out_buf + 4, adjusted_utc() - rtc_counter);
        break;
    case kUnimplemented:
        rc = -9;
        break;
    default:
        break;
    }
    write_ret(out_buf, out_len, 0);
    return done(rc);
}

Result handle_kd_request(std::uint32_t cmd, std::uint32_t out_buf, std::uint32_t out_len) {
    switch (cmd) {
    case 0x01:   // NWC24 suspend scheduler
    case 0x05:   // schedule span
    case 0x07:   // cleanup socket
    case 0x08:   // lock socket
    case 0x09:   // unlock socket
    case 0x1E:   // scheduler stat
        write_ret(out_buf, out_len, 0);
        return done(kOk);
    case 0x02:   // try suspend scheduler: keep the two startup probes pending
        if (suspend_phase == SuspendPhase::Boot) {
            boot_probe_seen = true;
            write_ret(out_buf, out_len, -42);
        } else if (suspend_phase == SuspendPhase::PostResumeProbe) {
            write_ret(out_buf, out_len, -42);
            suspend_phase = SuspendPhase::Ready;
        } else {
            write_ret(out_buf, out_len, 0);
        }
        return done(kOk);
    case 0x03:   // resume scheduler
        if (boot_probe_seen && suspend_phase == SuspendPhase::Boot) suspend_phase = SuspendPhase::PostResumeProbe;
        write_ret(out_buf, out_len, 0);
        return done(kOk);
    case 0x04:   // time triggers
        write_ret(out_buf, out_len, 0);
        if (out_buf && out_len >= 0x0C) {
            write_be32(out_buf + 4, 1);   // mail span (minutes)
            write_be32(out_buf + 8, 2);   // download span (minutes)
        }
        return done(kOk);
    case 0x06:   // startup socket (offline: return ok with zero result word)
        zero_guest(out_buf, out_len);
        write_ret(out_buf, out_len, 0);
        return done(kOk);
    case 0x0F:   // request generated user ID (stable local offline ID)
        if (out_buf && out_len >= 0x10) {
            zero_guest(out_buf, out_len);
            write_ret(out_buf, out_len, 0);
            write_be64(out_buf + 4, 0x000000014D4B5752ull);
            write_be32(out_buf + 0x0C, 1);   // NWC24CreationStage::Generated
        } else {
            write_ret(out_buf, out_len, 0);
        }
        return done(kOk);
    default:
        write_ret(out_buf, out_len, 0);
        return done(kOk);
    }
}

class KdTimeHandle final : public Handle {
public:
    Result ioctl(const Request& r) override { return handle_kd_time(r.arg[0], r.arg[1], r.arg[2], r.arg[3], r.arg[4]); }
    Result ioctlv(const Request& r) override {
        const std::uint32_t in_buf = r.in.empty() ? 0 : r.in[0].address;
        const std::uint32_t in_len = r.in.empty() ? 0 : r.in[0].size;
        const std::uint32_t out_buf = r.io.empty() ? 0 : r.io[0].address;
        const std::uint32_t out_len = r.io.empty() ? 0 : r.io[0].size;
        return handle_kd_time(r.arg[0], in_buf, in_len, out_buf, out_len);
    }
};

class KdRequestHandle final : public Handle {
public:
    Result ioctl(const Request& r) override { return handle_kd_request(r.arg[0], r.arg[3], r.arg[4]); }
    Result ioctlv(const Request& r) override {
        const std::uint32_t out_buf = r.io.empty() ? 0 : r.io[0].address;
        const std::uint32_t out_len = r.io.empty() ? 0 : r.io[0].size;
        return handle_kd_request(r.arg[0], out_buf, out_len);
    }
};

class NcdManageHandle final : public Handle {
public:
    Result ioctl(const Request&) override { return done(kOk); }
    Result ioctlv(const Request& r) override {
        constexpr std::array<std::uint8_t, 6> kOfflineMac = {0x02, 0x4D, 0x4B, 0x57, 0x00, 0x01};
        switch (r.arg[0]) {
        case 1:   // LOCKWIRELESSDRIVER
            write_vec_ret(r.io, 0, 0);
            if (!r.io.empty() && r.io[0].address && r.io[0].size >= 8) write_be32(r.io[0].address + 4, 1);
            return done(kOk);
        case 2:   // UNLOCKWIRELESSDRIVER
            write_vec_ret(r.io, 0, 0);
            return done(kOk);
        case 3:   // GETCONFIG
        case 5:   // READCONFIG (offline: zeroed / unconfigured)
            if (!r.io.empty() && r.io[0].address && r.io[0].size) zero_guest(r.io[0].address, r.io[0].size);
            write_vec_ret(r.io, r.io.size() > 1 ? 1 : 0, 0);
            if (r.io.size() > 1 && r.io[1].size >= 8) write_be32(r.io[1].address + 4, 0);
            return done(kOk);
        case 7:   // GETLINKSTATUS (0 = no link / offline)
            if (!r.io.empty() && r.io[0].address && r.io[0].size >= 8) {
                write_be32(r.io[0].address, 0);
                write_be32(r.io[0].address + 4, 0);
            }
            return done(kOk);
        case 8:   // GETWIRELESSMACADDRESS
            if (r.io.size() > 1 && r.io[1].address && r.io[1].size >= kOfflineMac.size())
                write_guest(r.io[1].address, kOfflineMac.data(), static_cast<std::uint32_t>(kOfflineMac.size()));
            write_vec_ret(r.io, 0, 0);
            return done(kOk);
        default:
            write_vec_ret(r.io, r.io.size() > 1 ? 1 : 0, 0);
            return done(kOk);
        }
    }
};

template <class H>
struct SimpleService final : Service {
    std::unique_ptr<Handle> open(const std::string&, std::uint32_t, std::int32_t&) override {
        return std::make_unique<H>();
    }
};

SimpleService<KdTimeHandle> kd_time_service;
SimpleService<KdRequestHandle> kd_request_service;
SimpleService<NcdManageHandle> ncd_manage_service;

} // namespace

void add_net_offline() {
    utc_diff = 0;
    rtc_counter = 0;
    suspend_phase = SuspendPhase::Boot;
    boot_probe_seen = false;
    add_service("/dev/net/kd/time", &kd_time_service);
    add_service("/dev/net/kd/request", &kd_request_service);
    add_service("/dev/net/ncd/manage", &ncd_manage_service);
}

} // namespace starlet::ios
