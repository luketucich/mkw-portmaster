#pragma once
#include <starlet/disc/stream_mix.hpp>
#include <cerrno>
#include <starlet/host/pad.hpp>
#include <csignal>
#include <cstdlib>
#include <string>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

namespace rgsp {
inline constexpr char socket_path[] = "/tmp/rgsp-connect/fx";
// A private, nonblocking datagram path to the receiver. A lost buffer must never stall a frame.
class Effects {
    int fd = -1;
public:
    Effects() {
        if (!std::getenv("RGSP_MIXER")) return;
        sockaddr_un addr{};
        addr.sun_family = AF_UNIX;
        std::memcpy(addr.sun_path,socket_path,sizeof socket_path);
        fd = socket(AF_UNIX, SOCK_DGRAM, 0);
        if (fd >= 0 && connect(fd,reinterpret_cast<sockaddr*>(&addr),sizeof addr)) {
            close(fd);
            fd = -1;
        }
    }
    ~Effects() { if (fd >= 0) close(fd); }
    bool push(const std::int16_t* pcm, std::size_t frames, unsigned rate) {
        if (fd < 0) return false;
        while (frames) {
            auto count = std::min<std::size_t>(frames,1024);
            iovec parts[2]{{&rate, sizeof rate},{const_cast<std::int16_t*>(pcm),count*4}};
            msghdr msg{};
            msg.msg_iov = parts;
            msg.msg_iovlen = 2;
            if (sendmsg(fd,&msg,MSG_DONTWAIT) < 0) {
                if (errno == EAGAIN || errno == ENOBUFS || errno == EINTR) return true;
                close(fd);
                fd = -1;
                return false;
            }
            frames -= count;
            pcm += count*2;
        }
        return true;
    }
};

inline std::atomic<int> preference{-1}; // Follow playback until the user overrides it.
inline std::atomic<unsigned> toggles{0};
// A local datagram is optional. Never stall input or signal the Python receiver.
inline bool phone_button(int action, const char* path) {
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    if (std::strlen(path) >= sizeof addr.sun_path) return false;
    std::strcpy(addr.sun_path, path);
    const char cmd = action == SIGUSR1 ? 'N' : action == SIGUSR2 ? 'P' : 'T';
    const int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (fd < 0) return false;
    const bool sent = sendto(fd, &cmd, 1, MSG_DONTWAIT,
        reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 1;
    close(fd);
    return sent;
}
inline void transport(int action) {
    if (std::getenv("RGSP_MIXER") && phone_button(action, "/tmp/rgsp-connect/transport")) return;
    int pid = 0;
    std::ifstream f("/tmp/rgsp-connect/player");
    if (!(f >> pid) || pid <= 1) return;
    struct stat running{}, expected{};
    const auto link = "/proc/" + std::to_string(pid) + "/exe";
    if (!stat(link.c_str(),&running) &&
        !stat("/mnt/SDCARD/App/PyUI/Arcade/music/librespot",&expected) &&
        running.st_dev == expected.st_dev && running.st_ino == expected.st_ino)
        kill(pid,action);
}
struct Chords {
    unsigned held = 0;
    int consume(starlet::host::Gamepad& pad) {
        using namespace starlet::host;
        const unsigned buttons = bit(Input::left_shoulder) | bit(Input::right_shoulder) |
                                 bit(Input::north) | bit(Input::west);
        const auto pressed = (pad.buttons & bit(Input::guide)) ? (pad.buttons & buttons) : 0u;
        const auto edge = pressed & ~held;
        held = (held & pad.buttons) | pressed;
        pad.buttons &= ~held;
        if (edge & bit(Input::west)) {
            preference.store(!quiet.load());
            quiet.store(preference.load() != 0);
            ++toggles;
        }
        if (edge & bit(Input::right_shoulder)) return SIGUSR1;
        if (edge & bit(Input::left_shoulder)) return SIGUSR2;
        if (edge & bit(Input::north)) return SIGHUP;
        return 0;
    }
};
inline void handle_music(starlet::host::Gamepad& pad) {
    static Chords keys;
    if (auto command = keys.consume(pad)) transport(command);
}
inline std::string marquee(std::string label, unsigned tick, unsigned width) {
    if (label.size() <= width) return label;
    label += "   /   ";
    return (label+label).substr((tick/340)%label.size(),width);
}
} // namespace rgsp
