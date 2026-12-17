#pragma once

#include <dlib/def.h>
#include <dlib/memory/larena.h>

typedef enum StackErr {
    STACK_ERR_NO_ERROR,
    STACK_ERR_NULL_STORAGE,
    STACK_ERR_NULL_ARENA,
    STACK_ERR_NULL_STACK,
    STACK_ERR_STACK_FULL,
    STACK_ERR_STACK_EMPTY,
    STACK_ERR_OUT_OF_BOUNDS,
    STACK_ERR_COUNT
} StackErr;

#define STACK_OK STACK_ERR_NO_ERROR

typedef struct Stack {
    u8* data;
    u32 element_size;
    u32 capacity;
    u32 count;
} Stack;

#define INVALID_STACK ((Stack){ 0 })

Stack stack_from_storage(void* storage, u32 element_size, u32 capacity);
Stack stack_create(LinearArena arena, u32 element_size, u32 capacity);
void* stack_push(Stack* s);
void  stack_pop(Stack* s);
void* stack_peek(const Stack* s);
void* stack_peek_at(const Stack* s, u32 index);
u32   stack_count(const Stack* s);
b8    stack_is_empty(const Stack* s);
b8    stack_is_full(const Stack* s);
void  stack_clear(Stack* s);

#define stack_push_val(s, T, val) (*(T*)stack_push(s) = (val))
#define stack_peek_as(s, T)       (*(T*)stack_peek(s))
#define stack_peek_at_as(s, T, i) (*(T*)stack_peek_at((s), (i)))

// Stack over a local array:  Rect clips[16]; Stack cs = STACK_FROM_ARRAY(clips);
#define STACK_FROM_ARRAY(arr) stack_from_storage((arr), (u32)sizeof((arr)[0]), (u32)(sizeof(arr) / sizeof((arr)[0])))

StackErr    stack_error(void);
const char* stack_err_str(StackErr err);

#define STACK_SUCCESS (stack_error() == STACK_OK)
#define STACK_LAST_ERR_STR stack_err_str(stack_error())

