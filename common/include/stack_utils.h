#ifndef STACK_UTILS_H
#define STACK_UTILS_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>


typedef struct {
    void* data;         //数据存储区
    size_t elem_size;   //单个元素的大小（字节）
    size_t top;         //栈顶索引
    size_t capacity;    //当前容量
} Stack;

//-----------------------------------核心接口----------------------------------------
void stack_init(Stack* stack, size_t elem_size);        //初始化栈
void stack_destroy(Stack* stack);                       //销毁栈（释放所有内存）
void stack_clear(Stack* stack);                         //清空栈（保留内存，复用）
bool stack_push(Stack* stack, const void* elem);        //压栈（自动扩容）。通过拷贝的方式将元素拷贝到栈中，调用方需要注意 “元素数据原本” 的内存管理
bool stack_pop(Stack* stack, void* out_elem);           //弹栈。将元素拷贝到out_elem上，调用方需要保证out_elem能够容纳栈元素
bool stack_top(const Stack* stack, void* out_elem);    //获取栈顶元素（不弹出）
bool stack_is_empty(const Stack* stack);                //判断栈是否为空
size_t stack_size(const Stack* stack);                  //获取栈当前元素数量


#endif //STACK_UTILS_H