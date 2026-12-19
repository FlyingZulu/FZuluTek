#ifndef R36_TARGET_MATH
#define R36_TARGET_MATH
float sinf(float);float cosf(float);float tanf(float);float exp2f(float);float sqrtf(float);
#define isfinite(x) __builtin_isfinite(x)
#endif
