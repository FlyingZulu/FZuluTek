#ifndef R34_BENCH_MATH_H
#define R34_BENCH_MATH_H
double sin(double);double cos(double);double pow(double,double);double sqrt(double);
double exp(double);double expm1(double);double tanh(double);double floor(double);double ceil(double);
float sinf(float);float cosf(float);float powf(float,float);float sqrtf(float);
float expf(float);float expm1f(float);float tanhf(float);float floorf(float);float ceilf(float);
#define isfinite(x) __builtin_isfinite(x)
#endif
