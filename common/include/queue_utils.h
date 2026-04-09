#ifndef QUEUE_UTILS_H
#define QUEUE_UTILS_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

//动态扩容队列（存储任意类型值）
typedef struct {
    void*  array;      //数据存储区
    size_t elem_size;  //单个元素大小(字节)
    size_t front;      //队头索引
    size_t count;      //元素数量
    size_t capacity;   //总容量
} Queue;


void queue_init(Queue* queue, size_t elem_size);            //初始化队列
void queue_destroy(Queue* queue);                           //销毁队列，释放内存
void queue_clear(Queue* queue);                             //清空队列（复用内存）
bool queue_enqueue(Queue* queue, const void* elem);         //入队（拷贝值）
bool queue_dequeue(Queue* queue, void* out_elem);           //出队（拷贝值到输出参数）
bool queue_front(const Queue* queue, void* out_elem);       //获取队首元素（不弹出）
bool queue_is_empty(const Queue* queue);                    //判断队列是否为空
size_t queue_size(const Queue* queue);                      //获取队列内元素数量


#endif