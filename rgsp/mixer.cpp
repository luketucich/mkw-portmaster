// Connect's stdout and the game's effects share the one physical SDL audio device.
// Stream only, no files. Keep the game producer nonblocking even on a slow receiver.
#include <SDL.h>
#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

int main() {
    if (SDL_Init(SDL_INIT_AUDIO) != 0) return 1;
    constexpr int block = 512;
    SDL_AudioSpec spec{};
    spec.freq = 44100;
    spec.channels = 2;
    spec.format = AUDIO_S16SYS;
    spec.samples = block;
    const auto dev = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
    if (!dev) return 2;
    const int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    sockaddr_un addr{};
    addr.sun_family = AF_UNIX;
    std::strcpy(addr.sun_path,"/tmp/rgsp-connect/fx");
    if (fd < 0 || bind(fd,reinterpret_cast<sockaddr*>(&addr),sizeof addr)) return 3;
    if (fcntl(0,F_SETFL,O_NONBLOCK)) return 4;
    SDL_PauseAudioDevice(dev,0);
    SDL_AudioStream* fx = nullptr;
    unsigned rate = 0;
    std::uint8_t packet[4100];
    std::int16_t music[block*2]{}, sound[block*2]{};
    std::size_t have = 0;
    bool end = false;
    while (!end) {
        for (int n=0;n<32;++n) {
            const auto size = recv(fd,packet,sizeof packet,MSG_DONTWAIT);
            if (size < 0) break;
            if (size <= 4 || size % 4) continue;
            unsigned source;
            std::memcpy(&source,packet,4);
            if (source != 32000 && source != 48000 && source != 44100) continue;
            if (source != rate) {
                if (fx) SDL_FreeAudioStream(fx);
                fx = SDL_NewAudioStream(AUDIO_S16SYS,2,source,AUDIO_S16SYS,2,44100);
                rate = source;
            }
            if (fx && SDL_AudioStreamAvailable(fx) < 6*block*4)
                SDL_AudioStreamPut(fx,packet+4,int(size-4));
        }
        if (SDL_GetQueuedAudioSize(dev) > 2*block*4) { SDL_Delay(3); continue; }
        while (have < sizeof music) {
            const auto count = read(0,reinterpret_cast<char*>(music)+have,sizeof music-have);
            if (count <= 0) {
                end = !count || (errno != EAGAIN && errno != EINTR);
                break;
            }
            have += count;
        }
        std::memset(sound,0,sizeof sound);
        if (fx) SDL_AudioStreamGet(fx,sound,sizeof sound);
        const std::size_t used = have & ~std::size_t(3);
        for (std::size_t i=0;i<used/2;++i)
            sound[i] = std::int16_t(std::clamp((music[i]*4 + sound[i]*3)/5, -32768, 32767));
        have -= used;
        if (have) std::memmove(music,reinterpret_cast<char*>(music)+used,have);
        if (SDL_QueueAudio(dev,sound,sizeof sound)) break;
    }
    if (fx) SDL_FreeAudioStream(fx);
    SDL_CloseAudioDevice(dev);
    close(fd);
    unlink(addr.sun_path);
    SDL_Quit();
}
