#ifndef OBJ_POOL_H
#define OBJ_POOL_H

#include <stdint.h>
#include <stdlib.h>
#include "mem_utils.h"

#define MAX_GEN_BIT_WIDTH 24            //最大代数宽度
#define ID_BIT_WIDTH 32                 //槽ID位宽。槽ID = 槽索引+1，空出 0 ID作为无效ID
#define INVALID_HANDLE (PoolHandle)0    //无效句柄

typedef uint64_t PoolHandle;            //定义句柄类型，低32位为ID，高24位留给代数（代数宽度由调用方自定义，上限24位）

typedef struct object_pool object_pool;     //前向声明
struct object_pool {
    char* slots;                    //槽池。每个槽为“对象+代数（可选）”
    uint32_t* free_slot_stack;      //空闲槽栈，栈底是首元素。栈元素是槽索引，槽索引加1为槽对应的ID
    uint32_t count;                 //空闲槽的个数，也作为空闲槽栈的栈顶指针，指向的是栈顶元素的下一个位置
    uint32_t capacity;              //槽池的容量
    uint32_t obj_size;              //对象的大小（字节单位）
    uint32_t generation_offset;     //考虑对齐后，代数在槽内的偏移位置（一般代数在后，从而便于获取对象数据）
    uint32_t slot_size;             //考虑对齐后，每个槽的大小（字节单位）
    uint8_t generation_byte_width;  //代数的字节宽度，由调用方给出，目的是尽可能以最小的宽度来对齐，来减小槽大小。最大值为3（24位）
};      //对象池



//初始化一个池。要给出对象的大小（字节单位）、池的容量、代数位宽。对齐值可以传递0或负数，表示不给出
object_pool* init_object_pool(size_t obj_size, uint32_t pool_capacity, uint8_t gen_bit_width, uint32_t alignment);
void obj_pool_destroy(object_pool* pool);

//释放对象以及对象的槽，句柄之后将无效
void obj_pool_freeObj(object_pool* pool, PoolHandle handle);

//返回对象的首地址，调用方需要强制类型转换。调用方通过该函数来获取池中对象的访问途径
void* obj_pool_getObj(const object_pool* pool, PoolHandle handle);

//分配一个槽，返回访问该槽的句柄。并不负责将对象存入槽中，由调用方通过obj_pool_getObj来获取对象地址，然后存入槽中
PoolHandle obj_pool_allocSlot(object_pool* pool);

#endif