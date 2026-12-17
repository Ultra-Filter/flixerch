#include "color.h"

Colorf color_to_colorf(Color c)
{
    Colorf res = {
        .r = (f32)((c & 0xFF000000) >> 24) / (f32)U8_MAX,
        .g = (f32)((c & 0x00FF0000) >> 16) / (f32)U8_MAX,
        .b = (f32)((c & 0x0000FF00) >> 8 ) / (f32)U8_MAX,
        .a = (f32)((c & 0x000000FF) >> 0 ) / (f32)U8_MAX
    };

    return res;
}