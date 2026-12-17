#pragma once

#include <dlib/def.h>

typedef union Vec2
{
    struct
    {
        f32 x, y;
    };
    struct
    {
        f32 u, v;
    };
    f32 arr[2];
} Vec2;

typedef union Vec3
{
    struct
    {
        f32 x, y, z;
    };
    struct
    {
        f32 u, v, w;
    };
    struct
    {
        f32 r, g, b;
    };
    f32 arr[3];
} Vec3;

typedef union Vec4
{
    struct
    {
        f32 x, y, z, w;
    };
    struct
    {
        f32 r, g, b, a;
    };
    f32 arr[4];
} Vec4;

typedef union UVec2
{
    struct
    {
        u32 x, y;
    };
    struct
    {
        u32 u, v;
    };
    u32 arr[2];
} UVec2;

typedef union UVec3
{
    struct
    {
        u32 x, y, z;
    };
    struct
    {
        u32 u, v, w;
    };
    struct
    {
        u32 r, g, b;
    };
    u32 arr[3];
} UVec3;

typedef union UVec4
{
    struct
    {
        u32 x, y, z, w;
    };
    struct
    {
        u32 r, g, b, a;
    };
    u32 arr[4];
} UVec4;



// Column Major
typedef union Mat4x4
{
    f32 arr[16];
    struct
    {
        f32
            a11, a21, a31, a41,
            a12, a22, a32, a42,
            a13, a23, a33, a43,
            a14, a24, a34, a44;
    };
    struct
    {
        Vec4 C1, C2, C3, C4;
    };
} Mat4x4;

typedef struct Transform2D {
    Vec2 position;
    Vec2 scale;
    f32 rotation;
} Transform2D;

typedef union Rect {
    struct { f32 x, y, w, h; };
    struct { Vec2 pos, scale; };
    f32     arr[ 4 ];
    Vec4 v;
} Rect;

static_assert(sizeof(Vec2)   == 8, "Expected Vec2 (a.k.a f32[2]) To Be Of Size 8 = 2 * 4");
static_assert(sizeof(Vec3)   == 12, "Expected Vec3 (a.k.a f32[3]) To Be Of Size 12 = 3 * 4");
static_assert(sizeof(Vec4)   == 16, "Expected Vec4 (a.k.a f32[4]) To Be Of Size 16 = 4 * 4");
static_assert(sizeof(Mat4x4) == 64, "Expected Mat4x4 (a.k.a f32[16]) To Be Of Size 64 = 16 * 4");
static_assert(sizeof(Rect)   == 16, "Expected Rcet (a.k.a f32[4]) To Be Of Size 16 = 4 * 4");
