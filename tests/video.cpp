#include "rgsp_video.hpp"
#include <algorithm>
#include <cassert>
#include <cstdlib>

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

int main() {
    using namespace rgsp::movie;
    assert(api().available());
    constexpr unsigned base = 0x80004000, src = base+4, y = base+4096;
    std::vector<unsigned char> ram(8192, 42);
    gc_mem = reinterpret_cast<std::uint8_t*>(reinterpret_cast<std::uintptr_t>(ram.data())-base);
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
