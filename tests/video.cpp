#include "rgsp_video.hpp"
#if defined(__aarch64__) || defined(__arm64__)
#include "rgsp_fast.hpp"
#include <map>
#include <cmath>
#include <random>
#endif
#include <algorithm>
#include <cassert>
#include <cstdlib>

constexpr unsigned base = 0x80004000, src = base+4, y = base+4096;
std::uint8_t* gc_mem;
std::uint32_t gc_io_read32(std::uint32_t) { std::abort(); }

// Encode a 16x16 synthetic checkerboard, then remove entropy stuffing.
std::vector<unsigned char> preview() {
    jpeg_compress_struct c{};
    jpeg_error_mgr err{};
    c.err = jpeg_std_error(&err);
    jpeg_create_compress(&c);
    unsigned char* bytes = nullptr;
    unsigned long length = 0;
    jpeg_mem_dest(&c, &bytes, &length);
    c.image_width = c.image_height = 16;
    c.input_components = 3;
    c.in_color_space = JCS_RGB;
    jpeg_set_defaults(&c);
    c.write_JFIF_header = FALSE;
    jpeg_set_quality(&c, 100, TRUE);
    jpeg_start_compress(&c, TRUE);
    unsigned char line[48];
    JSAMPROW row = line;
    for (int y=0; y<16; ++y) {
        for (int x=0; x<16; ++x) std::memset(line + x*3, (x/8 == y/8) ? 240 : 20, 3);
        jpeg_write_scanlines(&c, &row, 1);
    }
    jpeg_finish_compress(&c);
    jpeg_destroy_compress(&c);
    unsigned pos = 2;
    while (bytes[pos+1] != 0xda) pos += 2 + (bytes[pos+2]<<8) + bytes[pos+3];
    pos += 2 + (bytes[pos+2]<<8) + bytes[pos+3];
    std::vector<unsigned char> frame(bytes,bytes+pos);
    for (; pos<length; ++pos) {
        frame.push_back(bytes[pos]);
        if (bytes[pos]==0xff && pos+1<length && !bytes[pos+1]) ++pos;
    }
    std::free(bytes);
    return frame;
}

#if defined(__aarch64__) || defined(__arm64__)
static void transforms() {
    std::map<unsigned, std::string_view> wraps;
    rgsp::install_fast(wraps);
    assert(wraps.size() == 10 && wraps.at(0x80199cc4) == "FastConcat");
    gc_ctx c{};
    std::mt19937 gen(33);
    auto value = [&]() { return (int(gen()%2001)-1000)/137.f; };
    auto store = [](unsigned ptr, const float* v, int len) {
        for (int i=0; i<len; ++i) {
            std::uint32_t n;
            std::memcpy(&n, v+i, 4);
            n = __builtin_bswap32(n);
            std::memcpy(gcrt::host(ptr+4*i), &n, 4);
        }
    };
    for (unsigned n=0; n<1024; ++n) {
        float a[12], b[12], ab[12], v[3];
        std::generate_n(a,12,value);
        std::generate_n(b,12,value);
        if (!n) {
            std::fill_n(a,12,-0.f);
            std::fill_n(b,12,1.f);
            a[3] = 0.f;
        }
        for (int i=0; i<3; ++i) {
            auto m = a+4*i;
            for (int j=0; j<4; ++j) {
                float t = std::fma(m[1], b[4+j], m[0]*b[j]);
                t = std::fma(m[2], b[8+j], t);
                ab[i*4+j] = j<2 ? t : std::fma(m[3], float(j==3), t);
            }
            float yz = m[1]*b[1];
            v[i] = std::fma(m[2], b[2], m[0]*b[0]) + (yz+m[3]);
        }
        c.r[3] = base;
        c.r[4] = base+64;
        c.r[5] = base+64*(n%3);
        store(base,a,12);
        store(base+64,b,12);
        store(base+192,ab,12);
        wrap_FastConcat(&c,nullptr);
        assert(!std::memcmp(gcrt::host(c.r[5]),gcrt::host(base+192),48));
        store(base,a,12);
        store(base+64,b,12);
        store(base+192,v,3);
        wrap_FastVec(&c,nullptr);
        assert(!std::memcmp(gcrt::host(c.r[5]),gcrt::host(base+192),12));
        wrap_FastCopy(&c,nullptr);
        assert(!std::memcmp(gcrt::host(base),gcrt::host(base+64),48));
    }
    c.r[3] = 0x817fffe0;
    c.r[6] = 0;
    auto fallback = [](gc_ctx* ctx){ ++ctx->r[6]; };
    wrap_FastConcat(&c,fallback);
    wrap_FastVec(&c,fallback);
    wrap_FastCopy(&c,fallback);
    assert(c.r[6]==3);
}
#endif

int main() {
    using namespace rgsp::movie;
    assert(api().available());
    std::vector<unsigned char> ram(8192, 42);
    gc_mem = reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(ram.data())-base);
#if defined(__aarch64__) || defined(__arm64__)
    transforms();
    std::fill(ram.begin(),ram.end(),42);
#endif
    gc_ctx c{};
    c.r[4] = y;
    c.r[5] = y+256;
    c.r[6] = y+320;
    auto frame = preview();
    assert(frame.size()<4092);
    auto run = [&] {
        const auto size = __builtin_bswap32(static_cast<unsigned>(frame.size()));
        std::memcpy(ram.data(), &size, 4);
        std::copy(frame.begin(),frame.end(),ram.begin()+4);
        c.r[3] = src;
        wrap_RgspVideo(&c, [](gc_ctx* ctx){ assert(ctx->r[3] == src); ctx->r[3] = 7; });
        return c.r[3];
    };
    assert(run()==0);
    const auto* p = ram.data()+4096;
    assert(p[0]>235 && p[32]<25 && p[64]>235 && p[128]<25 && p[160]>235);
    assert(p[256]==128 && p[320]==128 && p[384]==42);
    std::fill(ram.begin()+4096,ram.end(),42);
    ++c.r[6];
    assert(run()==7);
    --c.r[6];
    frame[0] = 0;
    assert(run()==7);
    frame[0] = 0xff;
    frame.erase(frame.end()-8,frame.end()-2); // valid headers, incomplete stream
    assert(run()==7);
    assert(std::all_of(ram.begin()+4096,ram.end(),[](unsigned ch){return ch==42;}));
    frame=preview();
    assert(run()==0 && fast==2 && fallback==3);
    assert(!memory(0xfffffff0,32) && !memory(0x817ffff0,17));
    std::puts("Preview decode, tile layout, failure fallback and recovery OK");
}
