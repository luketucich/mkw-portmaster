#pragma once
#include "rgsp_video.hpp"
#include "rgsp_timing.hpp"
#include <arm_neon.h>

// RMCE01 v0 paired-single SDK operations on big-endian guest RAM.
// Load all inputs before writing, including for in-place transforms.
namespace rgsp::mat {
using V = float32x4_t;
inline V row(unsigned a) {
    return vreinterpretq_f32_u8(vrev32q_u8(vld1q_u8(gcrt::host(a))));
}
inline void put(unsigned a, V v) {
    vst1q_u8(gcrt::host(a), vrev32q_u8(vreinterpretq_u8_f32(v)));
}
inline V product(V a, V x, V y, V z) {
    V t = vmulq_laneq_f32(x, a, 0);
    t = vfmaq_laneq_f32(t, y, a, 1);
    t = vfmaq_laneq_f32(t, z, a, 2);
    // The final paired multiply-add touches only Z and W. Applying it
    // to X/Y as well would change the sign bit of some zero results.
    V out = vfmaq_laneq_f32(t, (V{0,0,0,1}), a, 3);
    return vcombine_f32(vget_low_f32(t), vget_high_f32(out));
}
inline void concat(unsigned a, unsigned b, unsigned dst) {
    V x = row(b), y = row(b+16), z = row(b+32);
    V p = product(row(a), x, y, z);
    V q = product(row(a+16), x, y, z);
    V r = product(row(a+32), x, y, z);
    put(dst, p);
    put(dst+16, q);
    put(dst+32, r);
}
inline void vector(unsigned a, unsigned b, unsigned dst) {
    V x = row(a), y = row(a+16), z = row(a+32);
    auto lo = vtrnq_f32(x, y), hi = vtrnq_f32(z, vdupq_n_f32(0));
    V p = vcombine_f32(vget_low_f32(lo.val[0]), vget_low_f32(hi.val[0]));
    V q = vcombine_f32(vget_low_f32(lo.val[1]), vget_low_f32(hi.val[1]));
    V r = vcombine_f32(vget_high_f32(lo.val[0]), vget_high_f32(hi.val[0]));
    V t = vcombine_f32(vget_high_f32(lo.val[1]), vget_high_f32(hi.val[1]));
    // Preserve the SDK's (x + z) + (y + translation) rounding order.
    V v = vmulq_n_f32(p, gc_u2f(gcrt::read32(b)));
    V w = vmulq_n_f32(q, gc_u2f(gcrt::read32(b+4)));
    v = vfmaq_n_f32(v, r, gc_u2f(gcrt::read32(b+8)));
    w = vaddq_f32(w, t);
    auto out = vrev32q_u8(vreinterpretq_u8_f32(vaddq_f32(v, w)));
    std::memcpy(gcrt::host(dst), &out, 12);
}
}

namespace rgsp {
template<class Map>
void install_fast(Map& wraps) {
    wraps.emplace(0x80199cc4, "FastConcat");
    wraps.emplace(0x80199c90, "FastCopy");
    wraps.emplace(0x8019a87c, "FastVec");
    // These SDK flush/invalidate loops are already no-ops in the
    // translator's unified memory model. Never skip zero or copy.
    for (auto pc : {0x801a1560, 0x801a158c, 0x801a15bc, 0x801a15ec, 0x801a1618, 0x801a1670})
        wraps.emplace(pc, "Coherent");
    wraps.emplace(0x8021cc20, "Bloom");
}
}

#define RGSP_FAST(name) extern "C" __attribute__((used,visibility("default"))) void wrap_##name
RGSP_FAST(FastConcat)(gc_ctx* c, gc_func orig) {
    using rgsp::movie::memory;
    if (!memory(c->r[3],48) || !memory(c->r[4],48) || !memory(c->r[5],48)) return orig(c);
    rgsp::mat::concat(c->r[3], c->r[4], c->r[5]);
}
RGSP_FAST(FastCopy)(gc_ctx* c, gc_func orig) {
    using rgsp::movie::memory;
    if (!memory(c->r[3],48) || !memory(c->r[4],48)) return orig(c);
    std::memmove(gcrt::host(c->r[4]), gcrt::host(c->r[3]), 48);
}
RGSP_FAST(FastVec)(gc_ctx* c, gc_func orig) {
    using rgsp::movie::memory;
    if (!memory(c->r[3],48) || !memory(c->r[4],12) || !memory(c->r[5],12)) return orig(c);
    rgsp::mat::vector(c->r[3], c->r[4], c->r[5]);
}
RGSP_FAST(Coherent)(gc_ctx*, gc_func) {}
RGSP_FAST(Bloom)(gc_ctx* c, gc_func orig) {
    // Bypass DrawPathBloom's six texture copies only during race scenes.
    if (!rgsp::KartTiming::race_info(gcrt::read32).instance) orig(c);
}
#undef RGSP_FAST
