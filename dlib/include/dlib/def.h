#pragma once

#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <float.h>
#include <stdalign.h>
#include <stdbool.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t  i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef float  f32;
typedef double f64;

typedef i8  b8;
typedef i32 b32;

#define U8_MAX  UINT8_MAX
#define U16_MAX UINT16_MAX
#define U32_MAX UINT32_MAX
#define U64_MAX UINT64_MAX

#define I8_MAX  INT8_MAX
#define I8_MIN  INT8_MIN
#define I16_MAX INT16_MAX
#define I16_MIN INT16_MIN
#define I32_MAX INT32_MAX
#define I32_MIN INT32_MIN
#define I64_MAX INT64_MAX
#define I64_MIN INT64_MIN

#define F32_MAX FLT_MAX
#define F32_POSITIVE_MIN FLT_MIN
#define F32_EPSILON FLT_EPSILON
#define F32_MIN (-FLT_MAX)

#define F64_MAX DBL_MAX
#define F64_MIN (-DBL_MAX)
#define F64_MIN_POSITIVE DBL_MIN
#define F64_EPSILON DBL_EPSILON

#if defined(_WIN32) || defined(_WIN64)
#   define DWINDOWS
#elif defined(__APPLE__) || defined(__mac__)
#   define DMAC
#elif defined(__linux__)
#   define DLINUX
#endif 

#ifdef __GNUC__
#   define maybe_unused __attribute__((unused))
#   define PRINTF_CHECK(fmt_idx, args_idx) __attribute__((format(printf, fmt_idx, args_idx)))
#else
#   define PRINTF_CHECK(fmt_idx, args_idx)  
#   define maybe_unused 
#endif

#define TODO(msg) assert(false && "TODO: " msg)
#define NOT_IMPLEMENTED() assert(false && "Not Implemented")
#define UNREACHABLE() assert(false && "Unreachable")

u64 maxu64(u64 a, u64 b);
u32 maxu32(u32 a, u32 b);
u16 maxu16(u16 a, u16 b);
u8  maxu8 (u8  a, u8  b);
i64 maxi64(i64 a, i64 b);
i32 maxi32(i32 a, i32 b);
i16 maxi16(i16 a, i16 b);
i8  maxi8 (i8  a, i8  b);
f64 maxf64(f64 a, f64 b);
f32 maxf32(f32 a, f32 b);
u64 minu64(u64 a, u64 b);
u32 minu32(u32 a, u32 b);
u16 minu16(u16 a, u16 b);
u8  minu8 (u8  a, u8  b);
i64 mini64(i64 a, i64 b);
i32 mini32(i32 a, i32 b);
i16 mini16(i16 a, i16 b);
i8  mini8 (i8  a, i8  b);
f64 minf64(f64 a, f64 b);
f32 minf32(f32 a, f32 b);

#ifndef MAX
#   define MAX(a, b) _Generic((a), \
        u64: maxu64,               \
        u32: maxu32,               \
        u16: maxu16,               \
        u8 : maxu8,                \
        i64: maxi64,               \
        i32: maxi32,               \
        i16: maxi16,               \
        i8 : maxi8,                \
        f64: maxf64,               \
        f32: maxf32                \
    )(a, b)
#endif

#ifndef MIN
#   define MIN(a, b) _Generic((a), \
        u64: minu64,               \
        u32: minu32,               \
        u16: minu16,               \
        u8 : minu8,                \
        i64: mini64,               \
        i32: mini32,               \
        i16: mini16,               \
        i8 : mini8,                \
        f64: minf64,               \
        f32: minf32                \
    )(a, b)
#endif

#define align_up_u64(x, a) (a ? MAX((a), (((x) + (a) - 1) & ~((a) - 1))) : a)
#define align_up(x, a) align_up_u64(((u64)(x)), ((u64)(a)))

#define ALIGN8  alignas(8)
#define ALIGN16 alignas(16)
#define ALIGN32 alignas(32)

#define ASSERT(cond, err) assert((cond) && err)

#define KB(n) ((1ULL << 10) * (n))
#define MB(n) ((1ULL << 20) * (n))
#define GB(n) ((1ULL << 30) * (n))


#define UNUSED_1(a) do { (void)(a); } while(0)
#define UNUSED_2(a, b) do { (void)(a); (void)(b); } while(0)
#define UNUSED_3(a, b, c) do { (void)(a); (void)(b); (void)(c); } while(0)
#define UNUSED_4(a, b, c, d) do { (void)(a); (void)(b); (void)(c); (void)(d); } while(0)
#define UNUSED_5(a, b, c, d, e) do { (void)(a); (void)(b); (void)(c); (void)(d); (void)(e); } while(0)

#define GET_UNUSED_MACRO(_1, _2, _3, _4, _5, NAME, ...) NAME
#define UNUSED(...) GET_UNUSED_MACRO(__VA_ARGS__, UNUSED_5, UNUSED_4, UNUSED_3, UNUSED_2, UNUSED_1)(__VA_ARGS__)
