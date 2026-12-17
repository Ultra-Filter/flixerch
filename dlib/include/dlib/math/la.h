#pragma once

#include <dlib/math/math_def.h>

#define vec2_zero() (Vec2){ .x = 0.0F, .y = 0.0F }
#define vec2_ones() (Vec2){ .x = 1.0F, .y = 1.0F }
#define vec2_e1()   (Vec2){ .x = 1.0F, .y = 0.0F }
#define vec2_e2()   (Vec2){ .x = 0.0F, .y = 1.0F }

Vec2 vec2(f32 x, f32 y);
Vec2 vec2_arr(f32 arr[2]);
Vec2 vec2v(f32 v);

Vec2 vec2_add(Vec2 v, Vec2 u);
Vec2 vec2_sub(Vec2 v, Vec2 u);
Vec2 vec2_mul(Vec2 v, Vec2 u);
Vec2 vec2_div(Vec2 v, Vec2 u);

Vec2 vec2_addv(Vec2 v, f32 val);
Vec2 vec2_subv(Vec2 v, f32 val);
Vec2 vec2_mulv(Vec2 v, f32 val);
Vec2 vec2_divv(Vec2 v, f32 val);

Vec2 vec2_from_angle(f32 angle);
Vec2 vec2_abs(Vec2 v);
Vec2 vec2_neg(Vec2 v);
Vec2 vec2_normalize(Vec2 v);
Vec2 vec2_powv(Vec2 v, f32 power);
Vec2 vec2_pow(Vec2 v, Vec2 power);
Vec2 vec2_activate(Vec2 v, f32 (*fun)(f32));
Vec2 vec2_rotate(Vec2 v, f32 angle);


f32 vec2_dot(Vec2 v, Vec2 u);
f32 vec2_len(Vec2 v);
f32 vec2_lensqr(Vec2 v);
f32 vec2_dist(Vec2 v, Vec2 u);
f32 vec2_distqr(Vec2 v, Vec2 u);
f32 vec2_angle(Vec2 v);
f32 vec2_max(Vec2 v);
f32 vec2_min(Vec2 v);
f32 vec2_avg(Vec2 v);

b8  vec2_is_zero(Vec2 v);

#define uvec2_zero() (UVec2){ .x = 0U, .y = 0U }
#define uvec2_ones() (UVec2){ .x = 1U, .y = 1U }
#define uvec2_e1()   (UVec2){ .x = 1U, .y = 0U }
#define uvec2_e2()   (UVec2){ .x = 0U, .y = 1U }

UVec2 uvec2(u32 x, u32 y);
UVec2 uvec2_arr(u32 arr[2]);
UVec2 uvec2v(u32 v);
UVec2 uvec2_add(UVec2 v, UVec2 u);
UVec2 uvec2_sub(UVec2 v, UVec2 u);
UVec2 uvec2_mul(UVec2 v, UVec2 u);
UVec2 uvec2_div(UVec2 v, UVec2 u);
UVec2 uvec2_addv(UVec2 v, u32 val);
UVec2 uvec2_subv(UVec2 v, u32 val);
UVec2 uvec2_mulv(UVec2 v, u32 val);
UVec2 uvec2_divv(UVec2 v, u32 val);
UVec2 uvec2_powv(UVec2 v, u32 power);
UVec2 uvec2_pow(UVec2 v, UVec2 power);
UVec2 uvec2_activate(UVec2 v, u32 (*fun)(u32));

Vec4 vec4(f32 x, f32 y, f32 z, f32 w);

UVec4 uvec4(u32 x, u32 y, u32 z, u32 w);
UVec4 uvec4_arr(u32 arr[ 4 ]);
