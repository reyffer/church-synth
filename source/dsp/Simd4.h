#pragma once

// Four floats at a time: SSE2 (Intel Macs, Windows), NEON (Apple Silicon) or plain C++.
// Just what the oscillators, the Section players and the body resonators need.

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
 #define CS_SIMD_SSE 1
 #include <emmintrin.h>
#elif defined(__ARM_NEON) || defined(__aarch64__) || defined(_M_ARM64)
 #define CS_SIMD_NEON 1
 #include <arm_neon.h>
#endif

#include <cmath>

namespace cs
{
#if CS_SIMD_SSE
struct f4
{
    __m128 v;
    f4() noexcept = default;
    f4 (__m128 x) noexcept : v (x) {}
    f4 (float x) noexcept : v (_mm_set1_ps (x)) {}
    static f4 load (const float* p) noexcept { return _mm_loadu_ps (p); }
    void store (float* p) const noexcept { _mm_storeu_ps (p, v); }
};
inline f4 operator+ (f4 a, f4 b) noexcept { return _mm_add_ps (a.v, b.v); }
inline f4 operator- (f4 a, f4 b) noexcept { return _mm_sub_ps (a.v, b.v); }
inline f4 operator* (f4 a, f4 b) noexcept { return _mm_mul_ps (a.v, b.v); }
inline f4 operator/ (f4 a, f4 b) noexcept { return _mm_div_ps (a.v, b.v); }
inline f4 min4 (f4 a, f4 b) noexcept { return _mm_min_ps (a.v, b.v); }
inline f4 max4 (f4 a, f4 b) noexcept { return _mm_max_ps (a.v, b.v); }
// Comparisons give a mask; maskOf (mask, x) = x where true, else 0.
inline f4 ge4 (f4 a, f4 b) noexcept { return _mm_cmpge_ps (a.v, b.v); }
inline f4 lt4 (f4 a, f4 b) noexcept { return _mm_cmplt_ps (a.v, b.v); }
inline f4 both4 (f4 a, f4 b) noexcept { return _mm_and_ps (a.v, b.v); }
inline f4 maskOf (f4 m, f4 x) noexcept { return _mm_and_ps (m.v, x.v); }
inline f4 select4 (f4 m, f4 a, f4 b) noexcept { return _mm_or_ps (_mm_and_ps (m.v, a.v), _mm_andnot_ps (m.v, b.v)); }
inline f4 sqrt4 (f4 a) noexcept { return _mm_sqrt_ps (a.v); }
inline f4 pair4 (float l, float r) noexcept { return _mm_unpacklo_ps (_mm_set_ss (l), _mm_set_ss (r)); } // l, r, 0, 0
inline float left4 (f4 a) noexcept { return _mm_cvtss_f32 (a.v); }
inline float right4 (f4 a) noexcept { return _mm_cvtss_f32 (_mm_shuffle_ps (a.v, a.v, 1)); }
inline void transpose4 (f4& a, f4& b, f4& c, f4& d) noexcept { _MM_TRANSPOSE4_PS (a.v, b.v, c.v, d.v); }
inline f4 floor4 (f4 a) noexcept // |a| < 2^31
{
    const __m128 t = _mm_cvtepi32_ps (_mm_cvttps_epi32 (a.v));
    return _mm_sub_ps (t, _mm_and_ps (_mm_cmpgt_ps (t, a.v), _mm_set1_ps (1.0f)));
}
inline float sum4 (f4 a) noexcept
{
    const __m128 t = _mm_add_ps (a.v, _mm_movehl_ps (a.v, a.v));
    return _mm_cvtss_f32 (_mm_add_ss (t, _mm_shuffle_ps (t, t, 1)));
}
#elif CS_SIMD_NEON
struct f4
{
    float32x4_t v;
    f4() noexcept = default;
    f4 (float32x4_t x) noexcept : v (x) {}
    f4 (float x) noexcept : v (vdupq_n_f32 (x)) {}
    static f4 load (const float* p) noexcept { return vld1q_f32 (p); }
    void store (float* p) const noexcept { vst1q_f32 (p, v); }
};
inline f4 operator+ (f4 a, f4 b) noexcept { return vaddq_f32 (a.v, b.v); }
inline f4 operator- (f4 a, f4 b) noexcept { return vsubq_f32 (a.v, b.v); }
inline f4 operator* (f4 a, f4 b) noexcept { return vmulq_f32 (a.v, b.v); }
inline f4 operator/ (f4 a, f4 b) noexcept { return vdivq_f32 (a.v, b.v); }
inline f4 min4 (f4 a, f4 b) noexcept { return vminq_f32 (a.v, b.v); }
inline f4 max4 (f4 a, f4 b) noexcept { return vmaxq_f32 (a.v, b.v); }
inline f4 ge4 (f4 a, f4 b) noexcept { return vreinterpretq_f32_u32 (vcgeq_f32 (a.v, b.v)); }
inline f4 lt4 (f4 a, f4 b) noexcept { return vreinterpretq_f32_u32 (vcltq_f32 (a.v, b.v)); }
inline f4 both4 (f4 a, f4 b) noexcept
{
    return vreinterpretq_f32_u32 (vandq_u32 (vreinterpretq_u32_f32 (a.v), vreinterpretq_u32_f32 (b.v)));
}
inline f4 maskOf (f4 m, f4 x) noexcept { return both4 (m, x); }
inline f4 select4 (f4 m, f4 a, f4 b) noexcept { return vbslq_f32 (vreinterpretq_u32_f32 (m.v), a.v, b.v); }
inline f4 sqrt4 (f4 a) noexcept { return vsqrtq_f32 (a.v); }
inline f4 pair4 (float l, float r) noexcept { return vsetq_lane_f32 (r, vsetq_lane_f32 (l, vdupq_n_f32 (0.0f), 0), 1); }
inline float left4 (f4 a) noexcept { return vgetq_lane_f32 (a.v, 0); }
inline float right4 (f4 a) noexcept { return vgetq_lane_f32 (a.v, 1); }
inline void transpose4 (f4& a, f4& b, f4& c, f4& d) noexcept
{
    const float32x4x2_t x = vtrnq_f32 (a.v, b.v), y = vtrnq_f32 (c.v, d.v);
    a.v = vcombine_f32 (vget_low_f32 (x.val[0]), vget_low_f32 (y.val[0]));
    b.v = vcombine_f32 (vget_low_f32 (x.val[1]), vget_low_f32 (y.val[1]));
    c.v = vcombine_f32 (vget_high_f32 (x.val[0]), vget_high_f32 (y.val[0]));
    d.v = vcombine_f32 (vget_high_f32 (x.val[1]), vget_high_f32 (y.val[1]));
}
inline f4 floor4 (f4 a) noexcept { return vrndmq_f32 (a.v); }
inline float sum4 (f4 a) noexcept
{
    const float32x2_t t = vadd_f32 (vget_low_f32 (a.v), vget_high_f32 (a.v));
    return vget_lane_f32 (vpadd_f32 (t, t), 0);
}
#else
struct f4
{
    float v[4];
    f4() noexcept = default;
    f4 (float x) noexcept { for (auto& e : v) e = x; }
    static f4 load (const float* p) noexcept { f4 r; for (int i = 0; i < 4; ++i) r.v[i] = p[i]; return r; }
    void store (float* p) const noexcept { for (int i = 0; i < 4; ++i) p[i] = v[i]; }
};
template <typename F> inline f4 each4 (f4 a, f4 b, F f) noexcept { f4 r; for (int i = 0; i < 4; ++i) r.v[i] = f (a.v[i], b.v[i]); return r; }
inline f4 operator+ (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return x + y; }); }
inline f4 operator- (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return x - y; }); }
inline f4 operator* (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return x * y; }); }
inline f4 operator/ (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return x / y; }); }
inline f4 min4 (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return y < x ? y : x; }); }
inline f4 max4 (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return y > x ? y : x; }); }
// Masks are 1 / 0 here.
inline f4 ge4 (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return x >= y ? 1.0f : 0.0f; }); }
inline f4 lt4 (f4 a, f4 b) noexcept { return each4 (a, b, [] (float x, float y) { return x < y ? 1.0f : 0.0f; }); }
inline f4 both4 (f4 a, f4 b) noexcept { return a * b; }
inline f4 maskOf (f4 m, f4 x) noexcept { return each4 (m, x, [] (float k, float y) { return k != 0.0f ? y : 0.0f; }); }
inline f4 select4 (f4 m, f4 a, f4 b) noexcept { f4 r; for (int i = 0; i < 4; ++i) r.v[i] = m.v[i] != 0.0f ? a.v[i] : b.v[i]; return r; }
inline f4 sqrt4 (f4 a) noexcept { f4 r; for (int i = 0; i < 4; ++i) r.v[i] = std::sqrt (a.v[i]); return r; }
inline f4 pair4 (float l, float r) noexcept { f4 x (0.0f); x.v[0] = l; x.v[1] = r; return x; }
inline float left4 (f4 a) noexcept { return a.v[0]; }
inline float right4 (f4 a) noexcept { return a.v[1]; }
inline void transpose4 (f4& a, f4& b, f4& c, f4& d) noexcept
{
    f4* m[4] = { &a, &b, &c, &d };
    for (int i = 0; i < 4; ++i)
        for (int j = i + 1; j < 4; ++j)
        {
            const float t = m[i]->v[j];
            m[i]->v[j] = m[j]->v[i];
            m[j]->v[i] = t;
        }
}
inline f4 floor4 (f4 a) noexcept { f4 r; for (int i = 0; i < 4; ++i) r.v[i] = std::floor (a.v[i]); return r; }
inline float sum4 (f4 a) noexcept { return a.v[0] + a.v[1] + a.v[2] + a.v[3]; }
#endif

// One lane with the same operations: a single voice shouldn't pay for four.
struct f1
{
    float v;
    f1() noexcept = default;
    f1 (float x) noexcept : v (x) {}
    static f1 load (const float* p) noexcept { return *p; }
    void store (float* p) const noexcept { *p = v; }
};
inline f1 operator+ (f1 a, f1 b) noexcept { return a.v + b.v; }
inline f1 operator- (f1 a, f1 b) noexcept { return a.v - b.v; }
inline f1 operator* (f1 a, f1 b) noexcept { return a.v * b.v; }
inline f1 operator/ (f1 a, f1 b) noexcept { return a.v / b.v; }
inline f1 min4 (f1 a, f1 b) noexcept { return b.v < a.v ? b.v : a.v; }
inline f1 max4 (f1 a, f1 b) noexcept { return b.v > a.v ? b.v : a.v; }
inline f1 ge4 (f1 a, f1 b) noexcept { return a.v >= b.v ? 1.0f : 0.0f; }
inline f1 lt4 (f1 a, f1 b) noexcept { return a.v < b.v ? 1.0f : 0.0f; }
inline f1 both4 (f1 a, f1 b) noexcept { return a.v * b.v; }
inline f1 maskOf (f1 m, f1 x) noexcept { return m.v != 0.0f ? x.v : 0.0f; }
inline f1 select4 (f1 m, f1 a, f1 b) noexcept { return m.v != 0.0f ? a.v : b.v; }
inline f1 floor4 (f1 a) noexcept { return std::floor (a.v); }
inline float sum4 (f1 a) noexcept { return a.v; }

inline f4& operator+= (f4& a, f4 b) noexcept { a = a + b; return a; }
inline f1& operator+= (f1& a, f1 b) noexcept { a = a + b; return a; }

template <typename V> inline constexpr int kLanes = 4;
template <> inline constexpr int kLanes<f1> = 1;

template <typename V>
inline V softClip4 (V x) noexcept // softClip() of MathUtil.h
{
    x = min4 (max4 (x, V (-3.0f)), V (3.0f));
    const V x2 = x * x;
    return x * (V (27.0f) + x2) / (V (27.0f) + V (9.0f) * x2);
}
} // namespace cs
