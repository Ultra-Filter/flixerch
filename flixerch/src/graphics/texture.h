#pragma once

#include <dlib/def.h>
#include "graphics/render_types.h"

#define INVALID_TEXTURE ((Texture){ 0 })

Texture texture_create(u8* pixels, u32 w, u32 h);
void    texture_destroy(Texture* tex);
void    texture_use(Texture tex);
b8      texture_is_valid(Texture tex);