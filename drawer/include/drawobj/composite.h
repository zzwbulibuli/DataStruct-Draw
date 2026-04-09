#ifndef COMPOSITE_H
#define COMPOSITE_H

#include "draw_obj_internal.h"

typedef void (*custom_data_free_func)(void*);
typedef struct {
    DrawObj basedata;
    DrawObjType custom_comp_type;       //注册的comp类型，默认为DRAW_OBJ_TYPE_COMP
    void* custom_data;                  //后端用来挂载一些描述组合对象的数据结构体。谁创建谁释放
    custom_data_free_func freefunc;     //需要回调函数，custom_data谁创建谁释放。因为free_comp_self并不知道该如何释放
} comp_obj;     //组合类型的绘制对象。组合类型本身不具有任何绘制对象方面的属性，所有绘制对象作为组合类型的孩子


//分配一个自定义组合类型，保证返回的类型值是连续分配的
//调用方需要保证同一个类型不重复分配
DrawObj_Global_ID comp_obj_alloc_custom_comp_type(void);

//设置自定义组合类型
void comp_obj_set_custom_comp_type(DrawObj_Global_ID obj, DrawObjType comp_type);

//设置自定义数据
void comp_obj_set_custom_data(DrawObj_Global_ID obj, const void* data);

//创建一个组合对象
DrawObj_Global_ID create_comp_obj(const void* data, custom_data_free_func freefunc, DrawObjType type);

void free_comp_obj(DrawObj_Global_ID obj);

#endif