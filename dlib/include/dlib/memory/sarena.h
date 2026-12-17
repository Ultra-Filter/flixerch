#pragma once

#include <dlib/memory/larena.h>

typedef struct ScopeArena {
    LinearArena arena;
    u64 mark;
} ScopeArena;

// not_this = NULL => returns the first arena, else returns the one that != not_this
ScopeArena sarena_get(LinearArena not_this);
void       sarena_release(ScopeArena* sarena);
void       sarena_init(u64 reserve);
void       sarena_shutdown(void);

