#pragma once
#include <complex>
#if defined(__ARM_NEON) && !defined(SPECTRUM_SCALAR)
#include <arm_neon.h>
#elif defined(__x86_64__) && defined(__GNUC__) && !defined(SPECTRUM_SCALAR)
#include <immintrin.h>
#endif
namespace spectrum
{
using Complex = std::complex<float>;
inline void scalar(Complex *a, Complex *b, const Complex *w, int count)
{
  for (int i = 0; i < count; i++)
  {
    auto x = a[i], y = b[i] * w[i];
    a[i] = x + y;
    b[i] = x - y;
  }
}
// Radix-2 stages have a power-of-two length. Four complex pairs per iteration.
#if defined(__ARM_NEON) && !defined(SPECTRUM_SCALAR)
inline void vectorStage(Complex *a, Complex *b, const Complex *w, int count)
{
  for (int i = 0; i < count; i += 4)
  {
    auto x = vld2q_f32(reinterpret_cast<float *>(a + i)),
         y = vld2q_f32(reinterpret_cast<float *>(b + i)),
         t = vld2q_f32(reinterpret_cast<const float *>(w + i));
    auto re = vsubq_f32(vmulq_f32(y.val[0], t.val[0]), vmulq_f32(y.val[1], t.val[1]));
    auto im = vaddq_f32(vmulq_f32(y.val[0], t.val[1]), vmulq_f32(y.val[1], t.val[0]));
    float32x4x2_t add = {{vaddq_f32(x.val[0], re), vaddq_f32(x.val[1], im)}};
    float32x4x2_t sub = {{vsubq_f32(x.val[0], re), vsubq_f32(x.val[1], im)}};
    vst2q_f32(reinterpret_cast<float *>(a + i), add);
    vst2q_f32(reinterpret_cast<float *>(b + i), sub);
  }
}
inline auto chooseStage() { return vectorStage; }
#elif defined(__x86_64__) && defined(__GNUC__) && !defined(SPECTRUM_SCALAR)
__attribute__((target("avx2"))) inline void vectorStage(Complex *a, Complex *b, const Complex *w,
                                                        int count)
{
  for (int i = 0; i < count; i += 4)
  {
    auto x = _mm256_loadu_ps(reinterpret_cast<float *>(a + i)),
         y = _mm256_loadu_ps(reinterpret_cast<float *>(b + i)),
         t = _mm256_loadu_ps(reinterpret_cast<const float *>(w + i));
    auto z = _mm256_addsub_ps(_mm256_mul_ps(_mm256_moveldup_ps(y), t),
                              _mm256_mul_ps(_mm256_movehdup_ps(y), _mm256_permute_ps(t, 0xb1)));
    _mm256_storeu_ps(reinterpret_cast<float *>(a + i), _mm256_add_ps(x, z));
    _mm256_storeu_ps(reinterpret_cast<float *>(b + i), _mm256_sub_ps(x, z));
  }
}
inline auto chooseStage()
{
  __builtin_cpu_init();
  return __builtin_cpu_supports("avx2") ? vectorStage : scalar;
}
#else
inline auto chooseStage() { return scalar; }
#endif
} // namespace spectrum
