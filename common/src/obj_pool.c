#include "obj_pool.h"
#include <stdalign.h>
#include <stdlib.h>
#include <string.h>


#define INVALID_ID (uint32_t)0              //无效ID
#define INVALID_GEN (uint32_t)0             //无效代数
#define DEFAULT_POOL_CAPACITY 1024          //默认池容量
#define BYTE_BIT_WIDTH 8                    //字节的位宽

#define HANDLE_ID(h) ((h) & 0xFFFFFFFFU)                                        //获取句柄的ID，h应当由调用方保证为句柄类型。ID为句柄的低32位
#define HANDLE_GEN(h) (((h) >> ID_BIT_WIDTH) & 0xFFFFFFU)                       //获取句柄的generation，h应当由调用方保证为句柄类型。代数最多24位
#define MAKE_HANDLE(idx, gen) (((uint64_t)(gen) << ID_BIT_WIDTH) | (idx))       //根据ID和generation产生一个句柄


//内部静态工具函数（前置声明）
static uint32_t get_generation_from_slot(char* slot, uint32_t offset, uint8_t gen_byte_size);
static void set_generation_to_slot(char* slot, uint32_t offset, uint8_t gen_byte_size, uint32_t gen);
static uint32_t new_generation(char* slot, uint32_t offset, uint8_t gen_byte_size);


//----------------------------------外部接口函数实现----------------------------------------
object_pool* init_object_pool(size_t obj_size, uint32_t pool_capacity, uint8_t gen_bit_width, uint32_t alignment) {
    if (gen_bit_width > MAX_GEN_BIT_WIDTH || gen_bit_width < 0) {
        printf("ERROR: [obj_pool] func: init_object_pool(). gen_bit_width is invalid, value:%u.\n", gen_bit_width);
        return NULL;
    }
    uint8_t gen_byte_width = (gen_bit_width + BYTE_BIT_WIDTH - 1) / BYTE_BIT_WIDTH;    //向上取整求代数的字节数

    object_pool* pool = (object_pool*)malloc(sizeof(object_pool));
    if (!pool) {
        printf("ERROR: [obj_pool] func: init_object_pool(). malloc pool failed.\n");
        return NULL;
    }

    pool->generation_byte_width = gen_byte_width;
    pool->obj_size = obj_size;

    if (alignment == 0) {       //用户未给出对齐值，则选择对齐最大对齐值（alignment无符号）
        alignment = alignof(max_align_t);       //获取最大对齐值
    }
    else if ((alignment & (alignment - 1)) != 0) {
        printf("ERROR: [obj_pool] func: init_object_pool(). alignment must be power of two.\n");
        free(pool);
        return NULL;
    }

    //计算代数偏移和槽大小
    size_t obj_align_size = (obj_size + alignment - 1) & ~(alignment - 1);     //对象对齐后的大小
    if ((obj_align_size - obj_size) >= gen_byte_width) {                    //如果对象的对齐空间内可以放入代数
        pool->generation_offset = obj_size;         //代数放到对象后面
        pool->slot_size = obj_align_size;           //槽大小就是对象对齐后的对其中间大小
    }
    else {                                                                  //对象的对齐空间内无法放入代数
        pool->generation_offset = obj_align_size;   //代数放到对象对齐空间后
        pool->slot_size = (obj_size + gen_byte_width + alignment - 1) & ~(alignment - 1);  //计算对齐后的槽大小
    }

    //分配槽内存
    pool->slots = (uint8_t*)calloc(pool_capacity, pool->slot_size);       //创建池，calloc初始化，所有槽的代数都为0
    if (!pool->slots) {
        printf("ERROR: [obj_pool] func: init_object_pool(). calloc slots failed.\n");
        free(pool);
        return NULL;
    }
    pool->capacity = pool_capacity;

    //初始化空闲槽栈
    pool->free_slot_stack = (uint32_t*)calloc(pool_capacity, sizeof(uint32_t));         //创建空闲槽栈
    if (!pool->free_slot_stack) {
        printf("ERROR: [obj_pool] func: init_object_pool(). calloc free_slot_stack failed.\n");
        free(pool->slots);
        free(pool);
        return NULL;
    }
    for (uint32_t i = 0; i < pool_capacity; i++) {
        pool->free_slot_stack[i] = pool_capacity - i - 1;       //倒序分配，使得栈顶元素初始时为0
    }
    pool->count = pool_capacity;

    return pool;
}

void obj_pool_destroy(object_pool* pool) {
    if (!pool) {
        printf("ERROR: [obj_pool] func: obj_pool_destroy(). pool is NULL.\n");
        return;
    }
    //按分配顺序反向释放内存
    free(pool->free_slot_stack);
    free(pool->slots);
    free(pool);
}

void obj_pool_freeObj(object_pool* pool, PoolHandle handle) {
    if (!pool) {
        printf("ERROR: [obj_pool] func: obj_pool_freeObj(). pool is NULL.\n");
        return;
    }
    if (handle == INVALID_HANDLE) {
        printf("ERROR: [obj_pool] func: obj_pool_freeObj(). handle is INVALID_HANDLE.\n");
        return;
    }

    uint32_t slot_id = HANDLE_ID(handle);
    if (slot_id == INVALID_ID || slot_id > pool->capacity) {
        printf("ERROR: [obj_pool] func: obj_pool_freeObj(). slot_id invalid, id:%u, capacity:%u.\n", slot_id, pool->capacity);
        return;
    }

    uint32_t slot_idx = slot_id - 1;                                    //ID = 索引+1
    char* slot = pool->slots + pool->slot_size * slot_idx;              //槽的首地址

    //校验代数（防止重复释放/非法释放）
    uint32_t cur_gen = get_generation_from_slot(slot, pool->generation_offset, pool->generation_byte_width);
    if (cur_gen != HANDLE_GEN(handle)) {
        printf("ERROR: [obj_pool] func: obj_pool_freeObj(). generation mismatch, cur:%u, handle:%u.\n", cur_gen, HANDLE_GEN(handle));
        return;
    }

    cur_gen++;          //代数自增
    set_generation_to_slot(slot, pool->generation_offset, pool->generation_byte_width, cur_gen);

    //将槽索引压回空闲栈
    pool->free_slot_stack[pool->count++] = slot_idx;                    //先压，再递增
}

void* obj_pool_getObj(const object_pool* pool, PoolHandle handle) {
    if (!pool) {
        printf("ERROR: [obj_pool] func: obj_pool_getObj(). pool is NULL.\n");
        return NULL;
    }
    if (handle == INVALID_HANDLE) {
        printf("ERROR: [obj_pool] func: obj_pool_getObj(). handle is INVALID_HANDLE.\n");
        return NULL;
    }

    uint32_t slot_id = HANDLE_ID(handle);
    if (slot_id == INVALID_ID || slot_id > pool->capacity) {
        printf("ERROR: [obj_pool] func: obj_pool_getObj(). slot_id invalid, id:%u, capacity:%u.\n", slot_id, pool->capacity);
        return NULL;
    }

    uint32_t slot_idx = slot_id - 1;                                    //ID = 索引+1
    char* slot = pool->slots + pool->slot_size * slot_idx;              //槽的首地址

    //校验代数
    uint32_t cur_gen = get_generation_from_slot(slot, pool->generation_offset, pool->generation_byte_width);
    if (cur_gen != HANDLE_GEN(handle)) {
        printf("ERROR: [obj_pool] func: obj_pool_getObj(). generation mismatch, cur gen:%u, handle gen:%u.\n", cur_gen, HANDLE_GEN(handle));
        return NULL;
    }

    //返回对象首地址（代数在偏移位置，对象地址等于槽首地址）
    return (void*)slot;
}

PoolHandle obj_pool_allocSlot(object_pool* pool) {
    if (!pool) {
        printf("ERROR: [obj_pool] func: obj_pool_allocSlot(). pool is NULL.\n");
        return INVALID_HANDLE;
    }
    if (pool->count <= 0 || pool->count > pool->capacity) {
        printf("ERROR: [obj_pool] func: obj_pool_allocSlot(). pool is full, count:%u, capacity:%u.\n", pool->count, pool->capacity);
        return INVALID_HANDLE;
    }

    uint32_t slot_idx = pool->free_slot_stack[--(pool->count)];     //先减，再取栈顶元素
    char* slot = pool->slots + pool->slot_size * slot_idx;          //slot的首地址

    uint32_t gen = new_generation(slot, pool->generation_offset, pool->generation_byte_width);
    return MAKE_HANDLE(slot_idx + 1, gen);
}


//------------------------------------内部工具函数-----------------------------------------
static uint32_t get_generation_from_slot(char* slot, uint32_t offset, uint8_t gen_byte_size) {
    if (!slot) {
        printf("ERROR: [obj_pool] func: get_generation_from_slot(). slot is NULL.\n");
        return INVALID_GEN;
    }
    uint32_t generation = 0;
    memcpy(&generation, slot + offset, gen_byte_size);
    return generation;
}

static void set_generation_to_slot(char* slot, uint32_t offset, uint8_t gen_byte_size, uint32_t gen) {
    if (!slot) {
        printf("ERROR: [obj_pool] func: set_generation_to_slot(). slot is NULL.\n");
        return;
    }
    memcpy(slot + offset, &gen, gen_byte_size);
}

static uint32_t new_generation(char* slot, uint32_t offset, uint8_t gen_byte_size) {
    uint32_t generation = 0;
    if (!slot) {
        printf("ERROR: [obj_pool] func: new_generation(). slot is NULL.\n");
        return INVALID_GEN;
    }

    memcpy(&generation, slot + offset, gen_byte_size);      //读取当前的代数
    generation++;       //新增一代
    memcpy(slot + offset, &generation, gen_byte_size);      //把新的代数写回对象池的原位置
    return generation;
}