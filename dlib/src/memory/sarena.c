#include <dlib/memory/sarena.h>

static _Thread_local LinearArena arenas[ 2 ];

ScopeArena sarena_get(LinearArena not_this) {
    ASSERT(arenas[ 0 ], "Uninitialized Scoped Arena Per This Thread");

    if (not_this && arenas[ 0 ] == not_this)
        return (ScopeArena){ .arena = arenas[ 1 ], .mark = arenas[ 1 ]->used };

    return (ScopeArena){ .arena = arenas[ 0 ], .mark = arenas[ 0 ]->used };
}

void sarena_release(ScopeArena *sarena) {
    ASSERT(sarena, "Scope Arena Argument Is NULL");
    ASSERT(sarena->arena, "Scope Arena Argument Is Invalid (Holds NULL Arena)");
    larena_rewind(sarena->arena, sarena->mark);
    *sarena = (ScopeArena){ 0 };
}

void sarena_init(u64 reserve) {
  ASSERT(reserve > 0, "Reserve Size Can Not Be 0");

  if (!arenas[ 0 ]) arenas[0] = larena_create(reserve, 0);
  if (!arenas[ 1 ]) arenas[1] = larena_create(reserve, 0);

  assert(arenas[0] && arenas[1]);
}

void sarena_shutdown(void) {
    if (arenas[ 0 ]) larena_destroy(&arenas[ 0 ]);
    if (arenas[ 1 ]) larena_destroy(&arenas[ 1 ]);
}
