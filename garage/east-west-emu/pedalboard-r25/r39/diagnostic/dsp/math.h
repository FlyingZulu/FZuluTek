#ifndef R39_BENCH_MATH_H
#define R39_BENCH_MATH_H
float sinf(float);float cosf(float);float powf(float,float);float sqrtf(float);
float expf(float);float expm1f(float);float tanhf(float);float floorf(float);float ceilf(float);
float exp2f(float);float tanf(float);
#define isfinite(x) __builtin_isfinite(x)
#endif
