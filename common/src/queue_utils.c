#include "queue_utils.h"
#include <stdlib.h>
#include <string.h>


#define QUEUE_INIT_CAPACITY  64
#define QUEUE_GROW_FACTOR    2

//静态扩容函数声明（内部使用）
static bool queue_resize(Queue* queue);


void queue_init(Queue* queue, size_t elem_size) {
    queue->elem_size = elem_size;
    queue->front = 0;
    queue->count = 0;
    queue->capacity = QUEUE_INIT_CAPACITY;
    queue->array = malloc(QUEUE_INIT_CAPACITY * elem_size);
}

void queue_destroy(Queue* queue) {
    free(queue->array);
    queue->array = NULL;
    queue->elem_size = 0;
    queue->front = 0;
    queue->count = 0;
    queue->capacity = 0;
}

void queue_clear(Queue* queue) {
    queue->front = 0;
    queue->count = 0;
}

bool queue_enqueue(Queue* queue, const void* elem) {
    if (queue->count >= queue->capacity) {
        if (!queue_resize(queue)) { return false; }
    }
    //计算入队位置（环形）
    size_t pos = (queue->front + queue->count) % queue->capacity;
    uint8_t* dst = (uint8_t*)queue->array + pos * queue->elem_size;
    memcpy(dst, elem, queue->elem_size);

    queue->count++;
    return true;
}

bool queue_dequeue(Queue* queue, void* out_elem) {
    if (queue_is_empty(queue)) { return false; }
    //拷贝队首元素
    uint8_t* src = (uint8_t*)queue->array + queue->front * queue->elem_size;
    memcpy(out_elem, src, queue->elem_size);

    //移动队首指针
    queue->front = (queue->front + 1) % queue->capacity;
    queue->count--;
    return true;
}

bool queue_front(const Queue* queue, void* out_elem) {
    if (queue_is_empty(queue)) { return false; }

    uint8_t* src = (uint8_t*)queue->array + queue->front * queue->elem_size;
    memcpy(out_elem, src, queue->elem_size);
    return true;
}

bool queue_is_empty(const Queue* queue) {
    return queue->count == 0;
}

size_t queue_size(const Queue* queue) {
    return queue->count;
}

//环形队列扩容：重新整理内存为连续布局
static bool queue_resize(Queue* queue) {
    size_t new_cap = queue->capacity * QUEUE_GROW_FACTOR;
    void* new_arr = malloc(new_cap * queue->elem_size);
    if (!new_arr) {
        return false;
    }

    //拷贝原有数据（环形 → 连续）
    for (size_t i = 0; i < queue->count; i++) {
        size_t old_pos = (queue->front + i) % queue->capacity;
        uint8_t* src = (uint8_t*)queue->array + old_pos * queue->elem_size;
        uint8_t* dst = (uint8_t*)new_arr + i * queue->elem_size;
        memcpy(dst, src, queue->elem_size);
    }

    //释放旧内存，更新队列信息
    free(queue->array);
    queue->array = new_arr;
    queue->capacity = new_cap;
    queue->front = 0;

    return true;
}