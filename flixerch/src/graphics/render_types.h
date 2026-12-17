#pragma once

#include <dlib/def.h>
#include <dlib/math/math_def.h>
#include "graphics/color.h"

#define RENDER_MAX_GRADIENT_COLORS_COUNT 4
#define RENDER_QUAD_SHADER_STORAGE_BINDING 0
#define RENDER_GLOBAL_UNIFORM_BINDING 0

typedef struct Texture {
    u32 ID;
    u32 w, h;
} Texture;

typedef struct QuadInstance {
    Vec4  rect; // x y w h
    Vec4  radii; // tl tr br bl
    UVec4 fill; // 4 colors (u32)
    UVec4 border; // 4 colors (u32)
    Vec4  shadow; // offset { x, y} blur spread
    Vec4  uv; // x y w h
    Vec4  clip; // x y w h
    f32   border_thickness;
    f32   rotation;
    u32   flags; // [0, 2] bg gradient type, [3, 5] bg colors count, [6, 8] border grad type, [9, 11] border colors count, [12] has texture
    u32   shadow_color;
    u32   tint;
    f32   expand; //  1 + (shadow ? blur + max(spread, 0) + max(abs(offset.x), abs(offset.y)): 0)
    f32   _pad[ 2 ];
} QuadInstance;

static_assert(sizeof(QuadInstance) == 144, "Quad Instance Expected To Be Of Size 144B");

typedef struct FillColor {
    Color colors[ RENDER_MAX_GRADIENT_COLORS_COUNT ];
    GradientType gradient_type;
    u32 colors_count;
} FillColor;

// top_left, top_right, bottom_right, bottom_left
typedef struct Border {
    union {
        struct { 
            f32 top_left, top_right, bottom_right, bottom_left; 
        };
        Vec4 r;
    } radii;
    f32 thickness;
    FillColor fill;
} Border;

typedef struct Shadow {
    Color color;
    f32 blur_radius, spread;
    Vec2 offset;
} Shadow;

typedef struct Quad {
    Rect rect, uv;
    f32 rotation;
    FillColor background;
    Border border;
    Shadow shadow;
    Texture texture;
    Color texture_tint;
} Quad;
