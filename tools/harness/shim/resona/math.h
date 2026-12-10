// Desktop stand-in for <resona/math.h>, only for tools/harness. The real header ships with
// Creator Lab; on the device these map to the SDK's own implementations.
#pragma once
#include <math.h>
#define RESONA_PI 3.14159265358979f
static inline float resona_sinf(float x) { return sinf(x); }
static inline float resona_cosf(float x) { return cosf(x); }
static inline float resona_expf(float x) { return expf(x); }
static inline float resona_exp2f(float x) { return exp2f(x); }
static inline float resona_log2f(float x) { return log2f(x); }
static inline float resona_sqrtf(float x) { return sqrtf(x); }
static inline float resona_fabsf(float x) { return fabsf(x); }
static inline float resona_tanhf(float x) { return tanhf(x); }
