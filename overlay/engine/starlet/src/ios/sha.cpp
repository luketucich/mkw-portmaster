// /dev/sha: Wii IOS SHA-1 engine (ioctlv 0 = Init, 1 = Update, 2 = Final).
// Self-contained RFC 3174 SHA-1 implementation with 1 input vector and 2 output
// vectors (0x1C-byte context, 0x14-byte digest), matching WiiBrew's /dev/sha layout.
#include "kernel.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace starlet::ios {
namespace {

constexpr std::uint32_t kShaInit = 0;
constexpr std::uint32_t kShaUpdate = 1;
constexpr std::uint32_t kShaFinal = 2;
constexpr std::uint32_t kContextSize = 0x1C;
constexpr std::uint32_t kDigestSize = 0x14;

inline std::uint32_t rotl32(std::uint32_t v, unsigned n) { return (v << n) | (v >> (32u - n)); }

inline std::uint32_t be32(const std::uint8_t* p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (std::uint32_t(p[2]) << 8) | p[3];
}

inline void put_be32(std::uint8_t* p, std::uint32_t v) {
    p[0] = std::uint8_t(v >> 24);
    p[1] = std::uint8_t(v >> 16);
    p[2] = std::uint8_t(v >> 8);
    p[3] = std::uint8_t(v);
}

struct Sha1State {
    std::array<std::uint32_t, 5> h{};
    std::array<std::uint8_t, 64> buf{};
    std::size_t buf_len = 0;
    std::uint64_t bit_count = 0;

    Sha1State() { reset(); }

    void reset() {
        h = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
        buf.fill(0);
        buf_len = 0;
        bit_count = 0;
    }

    static void compress(std::array<std::uint32_t, 5>& state, const std::uint8_t block[64]) {
        std::uint32_t w[80];
        for (int i = 0; i < 16; ++i) w[i] = be32(block + i * 4);
        for (int i = 16; i < 80; ++i) w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

        std::uint32_t a = state[0], b = state[1], c = state[2], d = state[3], e = state[4];
        for (int i = 0; i < 80; ++i) {
            std::uint32_t f = 0, k = 0;
            if (i < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999u;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            const std::uint32_t temp = rotl32(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rotl32(b, 30);
            b = a;
            a = temp;
        }
        state[0] += a;
        state[1] += b;
        state[2] += c;
        state[3] += d;
        state[4] += e;
    }

    void update(const std::uint8_t* data, std::size_t len) {
        if (!len) return;
        bit_count += std::uint64_t(len) * 8u;
        while (len > 0) {
            const std::size_t take = std::min(len, 64u - buf_len);
            std::memcpy(buf.data() + buf_len, data, take);
            buf_len += take;
            data += take;
            len -= take;
            if (buf_len == 64) {
                compress(h, buf.data());
                buf_len = 0;
            }
        }
    }

    std::array<std::uint8_t, kDigestSize> digest_snapshot() const {
        Sha1State copy = *this;
        copy.buf[copy.buf_len++] = 0x80;
        if (copy.buf_len > 56) {
            std::memset(copy.buf.data() + copy.buf_len, 0, 64 - copy.buf_len);
            compress(copy.h, copy.buf.data());
            copy.buf_len = 0;
        }
        std::memset(copy.buf.data() + copy.buf_len, 0, 56 - copy.buf_len);
        put_be32(copy.buf.data() + 56, std::uint32_t(copy.bit_count >> 32));
        put_be32(copy.buf.data() + 60, std::uint32_t(copy.bit_count));
        compress(copy.h, copy.buf.data());

        std::array<std::uint8_t, kDigestSize> out{};
        for (int i = 0; i < 5; ++i) put_be32(out.data() + i * 4, copy.h[i]);
        return out;
    }

    std::array<std::uint8_t, kContextSize> context_bytes() const {
        std::array<std::uint8_t, kContextSize> out{};
        for (int i = 0; i < 5; ++i) put_be32(out.data() + i * 4, h[i]);
        put_be32(out.data() + 20, std::uint32_t(bit_count >> 32));
        put_be32(out.data() + 24, std::uint32_t(bit_count));
        return out;
    }
};

class ShaHandle final : public Handle {
public:
    Result ioctlv(const Request& r) override {
        const std::uint32_t cmd = r.arg[0];
        if (r.in.size() != 1 || r.io.size() != 2) {
            log("IOS: /dev/sha unsupported vector shape cmd=%u in=%zu out=%zu\n", cmd, r.in.size(), r.io.size());
            return done(kEInval);
        }
        if (cmd != kShaInit && cmd != kShaUpdate && cmd != kShaFinal) {
            log("IOS: /dev/sha unknown cmd=%u\n", cmd);
            return done(kEInval);
        }
        const Vec& in_vec = r.in[0];
        const Vec& ctx_vec = r.io[0];
        const Vec& hash_vec = r.io[1];
        if (ctx_vec.size < kContextSize || hash_vec.size < kDigestSize) return done(kEInval);

        if (cmd == kShaInit) state_.reset();

        if (in_vec.size > 0) {
            const std::uint8_t* src = bytes(in_vec.address, in_vec.size);
            if (!src) return done(kEInval);
            state_.update(src, in_vec.size);
        }

        const auto ctx = state_.context_bytes();
        const auto digest = state_.digest_snapshot();
        if (!write_guest(ctx_vec.address, ctx.data(), ctx.size()) ||
            !write_guest(hash_vec.address, digest.data(), digest.size())) {
            return done(kEInval);
        }

        if (cmd == kShaFinal) state_.reset();
        return done(kOk);
    }

private:
    Sha1State state_;
};

struct ShaService final : Service {
    std::unique_ptr<Handle> open(const std::string&, std::uint32_t, std::int32_t&) override {
        return std::make_unique<ShaHandle>();
    }
};
ShaService sha_service;

} // namespace

void add_sha() { add_service("/dev/sha", &sha_service); }

} // namespace starlet::ios
