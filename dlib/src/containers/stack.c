#include <dlib/containers/stack.h>

static _Thread_local StackErr last_err = STACK_OK;

#define STACK_AT(s, i) (((s).data) + (s).element_size * (i))
#define STACK_RESET_ERR last_err = STACK_OK

Stack stack_from_storage(void* storage, u32 element_size, u32 capacity)
{
    STACK_RESET_ERR;
    if (!storage)
    {
        last_err = STACK_ERR_NULL_STORAGE;
        return INVALID_STACK;
    }

    Stack s = {
        .capacity     = capacity,
        .count        = 0,
        .data         = (u8*)storage,
        .element_size = element_size
    };

    return s;
}

Stack stack_create(LinearArena arena, u32 element_size, u32 capacity)
{
    STACK_RESET_ERR;
    if (!arena)
    {
        last_err = STACK_ERR_NULL_ARENA;
        return INVALID_STACK;
    }

    u8* data = larena_push_arr(arena, u8, capacity);

    return (Stack) {
        .capacity = capacity,
        .count = 0,
        .data = data,
        .element_size = element_size
    };
}

void* stack_push(Stack* s)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return NULL;
    }

    if (s->count >= s->capacity)
    {
        last_err = STACK_ERR_STACK_FULL;
        return NULL;
    }

    void* data = STACK_AT(*s, s->count);
    s->count++;

    return data;
}

void stack_pop(Stack* s)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return;
    }

    if (s->count == 0)
    {
        last_err = STACK_ERR_STACK_EMPTY;
        return;
    }

    s->count--;
}

void* stack_peek(const Stack* s)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return NULL;
    }

    if (s->count == 0)
    {
        last_err = STACK_ERR_STACK_EMPTY;
        return NULL;
    }

    return STACK_AT(*s, (*s).count - 1);
}

void* stack_peek_at(const Stack* s, u32 index)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return NULL;
    }

    if (s->count <= index)
    {
        last_err = STACK_ERR_OUT_OF_BOUNDS;
        return NULL;
    }

    return STACK_AT(*s, index);
}

u32 stack_count(const Stack* s)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return 0;
    }

    return s->count;
}

b8 stack_is_empty(const Stack* s)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return true;
    }

    return s->count == 0;
}

b8 stack_is_full(const Stack* s)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return true;
    }

    return s->count == s->capacity;
}

void stack_clear(Stack* s)
{
    STACK_RESET_ERR;
    if (!s)
    {
        last_err = STACK_ERR_NULL_STACK;
        return;
    }

    s->count = 0;
}

StackErr stack_error(void)
{
    return last_err;
}

const char* stack_err_str(StackErr err)
{
    static const char* err_strings[ STACK_ERR_COUNT ] = {
        [STACK_ERR_NO_ERROR]      = "No Error",
        [STACK_ERR_NULL_STORAGE]  = "NULL Storage",
        [STACK_ERR_NULL_ARENA]    = "NULL Arena",
        [STACK_ERR_NULL_STACK]    = "NULL Stack",
        [STACK_ERR_STACK_FULL]    = "Full Stack",
        [STACK_ERR_STACK_EMPTY]   = "Empty Stack",
        [STACK_ERR_OUT_OF_BOUNDS] = "Out Of Bounds",
    };

    if (err >= 0 && err < STACK_ERR_COUNT) return err_strings[err];
    return "Unknown Error";
}

