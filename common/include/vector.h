#ifndef VECTOR_H
#define VECTOR_H

#include <string.h>

typedef struct {
    void* data;     //data是 “指向动态数组的元素” 的数组。不考虑实现为指针数组，而是对象数组。
    size_t elem_size;  //每个元素的大小，单位是字节
    int size;
    int capacity;
} Vector;       //动态数组（整个动态数组）

void vector_init(Vector* v, size_t elem_size);

//通过拷贝的方式加入元素到动态数组中，调用方需要注意数据原本的内存管理（push后可以释放不再需要的数据原本）
void vector_push(Vector* v, const void* elem);

//弹出最后一个元素到elem_dst指向的位置上。不通过返回元素地址的方式，因为最后一个元素的内存区域在逻辑上已经是无效的了
void vector_pop(Vector* v, void* elem_dst);

//返回元素的首地址。因为直接获取元素的话，这个内存区域在逻辑上是仍然有效的。元素被删除后，指针才算失效，而这应由调用方自己负责
void* vector_get_elem(Vector* v, int idx);

void vector_remove_elem(Vector* v, int idx);

//释放整个动态数组，但不释放元素
void vector_destroy(Vector* v);

//交换两个元素（暂未实现）
void vector_swap_elem(Vector* v, int idxA, int idxB);

//将idxA指向的元素放入到idxB位置上

//插入元素到位置idx上

int vector_get_size(Vector* v);

#endif  // VECTOR_H