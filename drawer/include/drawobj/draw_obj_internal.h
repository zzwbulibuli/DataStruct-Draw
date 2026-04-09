#ifndef DRAW_OBJ_INTERNAL_H
#define DRAW_OBJ_INTERNAL_H

/*
    内部实现头文件
*/

#include "draw_obj.h"
#include "obj_pool.h"
#include "mem_utils.h"

#define INVALID_POOL_ID 0           //无效池ID，确定0是无效全局ID
typedef uint8_t POOL_ID;

//根据全局ID获取指向对象地址
DrawObj* draw_obj_pool_get(DrawObj_Global_ID ID);

//创建一个对象池。需要对象的大小、池的容量这两个参数
POOL_ID draw_obj_pool_create(size_t obj_size, uint32_t capacity);

//分配一个槽，并返回该对象的全局ID
DrawObj_Global_ID draw_obj_pool_alloc(POOL_ID pool_id);

//将一个对象从池中移出
void draw_obj_pool_free(DrawObj_Global_ID obj);

//绘制对象的创建与释放
void draw_obj_init(DrawObj_Global_ID obj, enum DrawObjType type, DrawObjFreeFunc free_self_func);
void draw_obj_free_self(DrawObj_Global_ID obj);
void draw_obj_free_all(DrawObj_Global_ID obj);

#endif