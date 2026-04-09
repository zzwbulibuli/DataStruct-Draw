#include "stack_utils.h"
#include <stdlib.h>
#include <string.h>

#define STACK_INIT_CAPACITY  64         //栈初始容量（可自行修改）
#define STACK_GROW_FACTOR    2          //栈扩容因子（满了自动扩容）

void stack_init(Stack* stack, size_t elem_size) {
    stack->elem_size = elem_size;
    stack->top = 0;
    stack->capacity = STACK_INIT_CAPACITY;
    stack->data = malloc(STACK_INIT_CAPACITY * elem_size);
}

void stack_destroy(Stack* stack) {
    free(stack->data);
    stack->data = NULL;
    stack->elem_size = 0;
    stack->top = 0;
    stack->capacity = 0;
}

void stack_clear(Stack* stack) {
    stack->top = 0;
}

static bool stack_resize(Stack* stack) {
    size_t new_cap = stack->capacity * STACK_GROW_FACTOR;
    void* new_arr = realloc(stack->data, new_cap * stack->elem_size);
    if (!new_arr) return false;

    stack->data = new_arr;
    stack->capacity = new_cap;
    return true;
}

bool stack_push(Stack* stack, const void* elem) {
    if (stack->top >= stack->capacity) {
        if (!stack_resize(stack)) return false;
    }

    uint8_t* dst = (uint8_t*)stack->data + stack->top * stack->elem_size;
    memcpy(dst, elem, stack->elem_size);
    stack->top++;
    return true;
}

bool stack_pop(Stack* stack, void* out_elem) {
    if (stack_is_empty(stack)) return false;

    stack->top--;
    uint8_t* src = (uint8_t*)stack->data + stack->top * stack->elem_size;
    memcpy(out_elem, src, stack->elem_size);
    return true;
}

bool stack_top(const Stack* stack, void* out_elem) {
    if (stack_is_empty(stack)) return false;

    uint8_t* src = (uint8_t*)stack->data + (stack->top - 1) * stack->elem_size;
    memcpy(out_elem, src, stack->elem_size);
    return true;
}

bool stack_is_empty(const Stack* stack) {
    return stack->top == 0;
}

size_t stack_size(const Stack* stack) {
    return stack->top;
}