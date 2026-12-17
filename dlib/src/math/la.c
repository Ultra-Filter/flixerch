#include <dlib/math/la.h>
#include <math.h>

Vec2 vec2(f32 x, f32 y) { return (Vec2){.x = x, .y = y}; }
Vec2 vec2_arr(f32 arr[2]) { return vec2(arr[0], arr[1]); }
Vec2 vec2v(f32 v) { return vec2(v, v); }

Vec2 vec2_add(Vec2 v, Vec2 u) { return vec2(v.x + u.x, v.y + u.y); }
Vec2 vec2_sub(Vec2 v, Vec2 u) { return vec2(v.x - u.x, v.y - u.y); }
Vec2 vec2_mul(Vec2 v, Vec2 u) { return vec2(v.x * u.x, v.y * u.y); }
Vec2 vec2_div(Vec2 v, Vec2 u) { return vec2(v.x / (u.x ? u.x : 1.0F), v.y / (u.y ? u.y : 1.0F)); }

Vec2 vec2_addv(Vec2 v, f32 val) { return vec2(v.x + val, v.y + val); }
Vec2 vec2_subv(Vec2 v, f32 val) { return vec2(v.x - val, v.y - val); }
Vec2 vec2_mulv(Vec2 v, f32 val) { return vec2(v.x * val, v.y * val); }
Vec2 vec2_divv(Vec2 v, f32 val) { return vec2(v.x / (val ? val : 1.0F), v.y / (val ? val : 1.0F)); }

Vec2 vec2_neg(Vec2 v) { return vec2(-v.x, -v.y); }
Vec2 vec2_normalize(Vec2 v)
{
    f32 l = vec2_len(v);
    return vec2_divv(v, l);
}
Vec2 vec2_powv(Vec2 v, f32 power) { return vec2(powf(v.x, power), powf(v.y, power)); }
Vec2 vec2_pow(Vec2 v, Vec2 power) { return vec2(powf(v.x, power.x), powf(v.y, power.y)); }

Vec2 vec2_abs(Vec2 v) { return vec2(fabsf(v.x), fabsf(v.y)); }
Vec2 vec2_from_angle(f32 angle) { return vec2(cosf(angle), sinf(angle)); }
Vec2 vec2_activate(Vec2 v, f32 (*fun)(f32)) { return fun ? vec2(fun(v.x), fun(v.y)) : v; }

Vec2 vec2_rotate(Vec2 v, f32 angle) { 
    f32 sina = sinf(angle);
    f32 cosa = cosf(angle);
    return vec2(v.x * cosa - v.y * sina, v.x * sina + v.y * cosa);
}

f32 vec2_dot(Vec2 v, Vec2 u) { return v.x * u.x + v.y * u.y; }
f32 vec2_len(Vec2 v) { return sqrtf(v.x * v.x + v.y * v.y); }
f32 vec2_lensqr(Vec2 v) { return v.x * v.x + v.y * v.y; }
f32 vec2_dist(Vec2 v, Vec2 u) { return vec2_len(vec2_sub(v, u)); }
f32 vec2_distqr(Vec2 v, Vec2 u) { return vec2_lensqr(vec2_sub(v, u)); }
f32 vec2_angle(Vec2 v) { return atan2f(v.y, v.x); }

f32 vec2_max(Vec2 v) { return fmaxf(v.x, v.y); }

f32 vec2_min(Vec2 v) { return fminf(v.x, v.y); }

f32 vec2_avg(Vec2 v) { return 0.5F * (v.x + v.y); }

b8 vec2_is_zero(Vec2 v) { return fabsf(v.x) < F32_EPSILON && fabsf(v.y) < F32_EPSILON; }

UVec2 uvec2(u32 x, u32 y){ return (UVec2){ .x = x, .y = y }; }

Vec4 vec4(f32 x, f32 y, f32 z, f32 w){ return (Vec4){ .x = x, .y = y, .z= z, .w = w}; }

UVec4 uvec4(u32 x, u32 y, u32 z, u32 w){ return (UVec4){ .x = x, .y= y, .z = z, .w = w }; }

UVec4 uvec4_arr(u32 arr[4]) { return uvec4(arr[0], arr[1], arr[2], arr[3]); }
