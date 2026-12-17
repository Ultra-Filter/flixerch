#include <dlib/math/geometry.h>
#include <dlib/math/la.h>

Rect rect(f32 x, f32 y, f32 w, f32 h) { 
    return (Rect){.x = x, .y = y, .w = w, .h = h}; 
}

Rect rect_vec(Vec2 pos, Vec2 scale) { 
    return (Rect){.pos = pos, .scale = scale}; 
}

Rect rect_arr(const f32 arr[4]) { 
    return rect(arr[0], arr[1], arr[2], arr[3]); 
}

Vec2 rect_center(Rect r) { 
    return vec2_add(r.pos, vec2_mulv(r.scale, 0.5F)); 
}

Rect rect_translate(Rect r, Vec2 translation) { 
    return rect_vec(vec2_add(r.pos, translation), r.scale); 
}

Rect rect_scale(Rect r, Vec2 scale_factors) { 
    return rect_vec(r.pos, vec2_mul(r.scale, scale_factors)); 
}

Rect rect_scale_v(Rect r, f32 scale_factor) { 
    return rect_vec(r.pos, vec2_mulv(r.scale, scale_factor)); 
}

Rect rect_scale_keep_center(Rect r, Vec2 scale_factors) {
    Vec2 to_translate = vec2_mul(vec2_mulv(r.scale, 0.5F), vec2_neg(vec2_subv(scale_factors, 1.0F)));
    Rect scaled = rect_scale(r, scale_factors);
    return rect_translate(scaled, to_translate);
}

Rect rect_scale_keep_center_v(Rect r, f32 scale_factor)
{
    Vec2 to_translate = vec2_mul(vec2_mulv(r.scale, 0.5F), vec2v(1.0F - scale_factor));
    Rect scaled = rect_scale_v(r, scale_factor);
    return rect_translate(scaled, to_translate);
}

Rect rect_scale_addv(Rect r, f32 scale_to_add) { 
    return rect_vec(r.pos, vec2_addv(r.scale, scale_to_add)); 
}

Rect rect_scale_add_keep_center_v(Rect r, f32 scale_to_add) { 
    r.scale = vec2_addv(r.scale, scale_to_add);
    r.pos   = vec2_subv(r.pos, scale_to_add * 0.5);
    return r;
}

void rect_get_corners(Rect r, Vec2 corners[4])
{
    corners[ 0 ] = vec2(r.x, r.y);
    corners[ 0 ] = vec2(r.x + r.w, r.y);
    corners[ 0 ] = vec2(r.x + r.w, r.y + r.h);
    corners[ 0 ] = vec2(r.x, r.y + r.h);
}
