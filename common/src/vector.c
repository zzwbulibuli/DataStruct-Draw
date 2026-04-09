#include "vector.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#define DEFAULT_CAPACITY 8

void vector_init(Vector* v, size_t elem_size) {
    v->data = malloc(DEFAULT_CAPACITY * elem_size);
    if (!v->data) {
        fprintf(stderr, "Vector initialization failed.\n");
        exit(EXIT_FAILURE);
    }
    v->elem_size = elem_size;
    v->capacity = DEFAULT_CAPACITY;
    v->size = 0;
}

void vector_push(Vector* v, const void* elem) {
    if (!v) return;
    if (v->size >= v->capacity) {
        void** temp = (void**)realloc(v->data, 2 * v->capacity * sizeof(void*));
        if (!temp) {
            fprintf(stderr, "ALLOCATION FAILURE.\n");
            exit(EXIT_FAILURE);
        }
        v->data = temp;
        v->capacity *= 2;
    }

    char* elem_start = (char*)v->data + v->size * v->elem_size;     //计算elem的拷贝起点。注意先对v->data做类型转变，才能进行地址运算
    memcpy(elem_start, elem, v->elem_size);
    v->size++;
}

void vector_pop(Vector* v, void* elem_dst) {
    if (!v || v->size == 0 || !elem_dst) return;
    v->size--;

    size_t elem_size = v->elem_size;
    char* elem_start_loc = (char*)v->data + v->size * elem_size;
    memcpy(elem_dst, elem_start_loc, elem_size);
}

void* vector_get_elem(Vector* v, int idx) {
    if (!v || idx < 0 || idx >= v->size) return;
    return (char*)v->data + idx * v->elem_size;
}

void vector_remove_elem(Vector* v, int idx) {
    if (!v || idx < 0 || idx >= v->size) return NULL;
    char* base_loc = (char*)v->data;
    size_t elem_size = v->elem_size;
    if (idx < v->size - 1) {
        memmove(base_loc + idx * elem_size,
            base_loc + (idx + 1) * elem_size,
            (v->size - idx - 1) * elem_size);
    }
    v->size--;
}

void vector_destroy(Vector* v) {       //由调用者来释放元素。因为元素类型和存储期是不确定的，可能元素是自动存储期
    if (v->data) {
        free(v->data);
        v->data = NULL;
    }
    v->size = 0;
    v->capacity = 0;
}

inline int vector_get_size(Vector* v) {
    return v->size;
}