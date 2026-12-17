#pragma once

#include <dlib/math/math_def.h>

Rect rect(f32 x, f32 y, f32 w, f32 h);
Rect rect_vec(Vec2 pos, Vec2 scale);
Rect rect_arr(const f32 arr[ 4 ]);

Vec2 rect_center(Rect r);
Vec2 rect_dims(Rect r);
Rect rect_translate(Rect r, Vec2 translation);

Rect rect_scale(Rect r, Vec2 scale_factors);
Rect rect_scale_v(Rect r, f32 scale_factor);
Rect rect_scale_keep_center(Rect r, Vec2 scale_factors);
Rect rect_scale_keep_center_v(Rect r, f32 scale_factor);
Rect rect_scale_add(Rect r, Vec2 scale_to_add);
Rect rect_scale_addv(Rect r, f32 scale_to_add);
Rect rect_scale_add_keep_center(Rect r, Vec2 scale_to_add);
Rect rect_scale_add_keep_center_v(Rect r, f32 scale_to_add);

void rect_get_corners(Rect r, Vec2 corners[4]);

