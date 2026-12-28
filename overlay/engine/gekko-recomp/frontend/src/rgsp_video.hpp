#pragma once
// Optional acceleration for the animated menu previews. Keep the original
// decoder reachable for every unsupported format, layout and driver failure.
#include "gcrt/runtime.hpp"
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <csetjmp>
#include <dlfcn.h>
#include <jpeglib.h>
#include <vector>

namespace rgsp::movie {
struct Api {
#ifdef RGSP_JPEG_TEST
    void* lib = dlopen(nullptr, RTLD_LOCAL | RTLD_NOW);
#else
    void* lib = dlopen("/mnt/SDCARD/spruce/flip/lib/libjpeg.so.8", RTLD_LOCAL | RTLD_NOW);
#endif
#define RGSP_JPEG(name) decltype(&jpeg_##name) name = lib ? reinterpret_cast<decltype(name)>(dlsym(lib, "jpeg_" #name)) : nullptr
    RGSP_JPEG(std_error);
    RGSP_JPEG(CreateDecompress);
    RGSP_JPEG(mem_src);
    RGSP_JPEG(read_header);
    RGSP_JPEG(start_decompress);
    RGSP_JPEG(read_raw_data);
    RGSP_JPEG(finish_decompress);
    RGSP_JPEG(destroy_decompress);
#undef RGSP_JPEG
    bool available() const {
        return std_error && CreateDecompress && mem_src && read_header && start_decompress &&
               read_raw_data && finish_decompress && destroy_decompress;
    }
};
inline const Api& api() {
    static const Api jpeg;
    return jpeg;
}

inline bool memory(std::uint32_t address, std::uint32_t count) {
    return (address >= 0x80004000 && std::uint64_t(address) + count <= 0x81800000) ||
           (address >= 0x90000000 && std::uint64_t(address) + count <= 0x94000000);
}

struct Decoder {
    std::vector<unsigned char> jpeg, pixels;
    unsigned width = 0, height = 0;
    jpeg_decompress_struct dec{};
    jpeg_error_mgr error{};
    std::jmp_buf bail;

    // THP omits the zero following an FF byte in the entropy data. Accept
    // only the single-scan 4:2:0 frames with no restart markers used here.
    bool unpack(const unsigned char* src, unsigned size) {
        if (size < 32 || size > 512 * 1024 || src[0] != 0xff || src[1] != 0xd8) return false;
        unsigned end = size;
        while (end > size - 3 && src[end-1] == 0) --end;
        if (src[end-2] != 0xff || src[end-1] != 0xd9) return false;
        end -= 2;
        width = height = 0;
        unsigned at = 2;
        while (at + 4 <= end && at < 2048 && src[at] == 0xff) {
            const auto* p = src + at;
            const unsigned len = (p[2] << 8) | p[3];
            if (len < 2 || at + 2 + len > end) return false;
            at += 2 + len;
            if (p[1] == 0xc0) {
                if (width || len != 17 || p[4] != 8 || p[9] != 3 ||
                    p[11] != 0x22 || p[14] != 0x11 || p[17] != 0x11) return false;
                height = (p[5] << 8) | p[6];
                width = (p[7] << 8) | p[8];
                if (!width || !height || width > 768 || height > 768 || (width | height) % 16) return false;
            } else if (p[1] == 0xda) {
                if (!width || len != 12 || p[4] != 3 || at >= end) return false;
                jpeg.assign(src, src + at);
                for (; at < end; ++at) {
                    jpeg.push_back(src[at]);
                    if (src[at] == 0xff) jpeg.push_back(0);
                }
                jpeg.push_back(0xff);
                jpeg.push_back(0xd9);
                return true;
            } else if (p[1] != 0xdb && p[1] != 0xc4) return false;
        }
        return false;
    }

    // All libjpeg calls use plain C objects. No C++ destructors cross the
    // error jump, and a partial image never reaches the game's buffers.
    static void failed(j_common_ptr c) {
        std::longjmp(static_cast<Decoder*>(c->client_data)->bail, 1);
    }
    static void message(j_common_ptr c, int level) {
        if (level < 0) failed(c);
    }
    bool decode() {
        const auto& j = api();
        if (!j.available()) return false;
        pixels.resize(width * height * 3 / 2);
        dec = {};
        dec.err = j.std_error(&error);
        dec.client_data = this;
        error.error_exit = failed;
        error.emit_message = message;
        if (setjmp(bail)) {
            j.destroy_decompress(&dec);
            return false;
        }
        j.CreateDecompress(&dec, JPEG_LIB_VERSION, sizeof(dec));
        j.mem_src(&dec, jpeg.data(), jpeg.size());
        if (j.read_header(&dec, TRUE) != JPEG_HEADER_OK || dec.image_width != width ||
            dec.image_height != height || dec.num_components != 3 || dec.jpeg_color_space != JCS_YCbCr)
            failed(reinterpret_cast<j_common_ptr>(&dec));
        dec.raw_data_out = TRUE;
        if (!j.start_decompress(&dec)) failed(reinterpret_cast<j_common_ptr>(&dec));
        JSAMPROW rows[32];
        JSAMPARRAY planes[] = {rows, rows + 16, rows + 24};
        const unsigned area = width * height;
        for (unsigned y = 0; y < height; y += 16) {
            for (unsigned r = 0; r < 16; ++r) rows[r] = pixels.data() + (y+r)*width;
            for (unsigned r = 0; r < 8; ++r) {
                rows[16+r] = pixels.data() + area + (y/2+r)*(width/2);
                rows[24+r] = rows[16+r] + area/4;
            }
            if (j.read_raw_data(&dec, planes, 16) != 16) failed(reinterpret_cast<j_common_ptr>(&dec));
        }
        const bool ok = j.finish_decompress(&dec);
        j.destroy_decompress(&dec);
        return ok;
    }

    static void tile(const unsigned char* src, unsigned char* dst, unsigned w, unsigned h) {
        for (unsigned y = 0; y < h; y += 4)
            for (unsigned x = 0; x < w; x += 8) {
                for (unsigned r = 0; r < 4; ++r) std::memcpy(dst + 8*r, src + (y+r)*w + x, 8);
                dst += 32;
            }
    }
    bool run(const gc_ctx* c) {
        const auto src = c->r[3], y = c->r[4], u = c->r[5], v = c->r[6];
        if (!memory(src-4, 4) || (src & 3)) return false;
        const auto n = gcrt::read32(src-4);
        if (!memory(src,n) || !unpack(gcrt::host(src),n)) return false;
        const unsigned a = width * height;
        if (!memory(y,a+a/2) || u != y+a || v != u+a/4 ||
            (src < v+a/4 && src+n > y) || !decode()) return false;
        tile(pixels.data(),gcrt::host(y),width,height);
        tile(pixels.data()+a,gcrt::host(u),width/2,height/2);
        tile(pixels.data()+a+a/4,gcrt::host(v),width/2,height/2);
        return true;
    }
};

inline unsigned fast = 0, fallback = 0;
} // namespace rgsp::movie

extern "C" __attribute__((used,visibility("default"))) void wrap_RgspVideo(gc_ctx* c, gc_func original) {
    static rgsp::movie::Decoder decoder;
    if (decoder.run(c)) {
        ++rgsp::movie::fast;
        c->r[3] = 0;
    } else {
        ++rgsp::movie::fallback;
        original(c);
    }
}
