#include "composite.h"

//-------------------------分配类型函数-----------------------------------------
#define COMP_TYPE_START  (DRAW_OBJ_TYPE_COMP + 1)       //组合类型的起始分配类型值

static DrawObjType g_next_comp_type = COMP_TYPE_START;

DrawObj_Global_ID comp_obj_alloc_custom_comp_type(void) {
    return g_next_comp_type++;
}


//-------------------------组合对象模块对象池管理（单池）------------------------
#define COMP_OBJ_POOL_CAPACITY 128                       //组合对象池的初始容量

static POOL_ID g_comp_pool_id = INVALID_POOL_ID;

//懒加载初始化组合对象池
static void comp_pool_init(void) {
    if (g_comp_pool_id == INVALID_POOL_ID) {
        //组合类型只有一类结构体
        g_comp_pool_id = draw_obj_pool_create(sizeof(comp_obj), COMP_OBJ_POOL_CAPACITY);
    }
}


//----------------------------释放组合类型的回调函数-----------------------------
static void free_comp_self(DrawObj* obj) {
    comp_obj* comp = (comp_obj*)obj;
    if (comp->custom_data) {
        comp->freefunc(comp->custom_data);
    }
    return;
}

//-------------------------------外部接口函数-----------------------------------
void free_comp_obj(DrawObj_Global_ID obj) {
    draw_obj_free_all(obj);
}

DrawObj_Global_ID create_comp_obj(const void* data, custom_data_free_func freefunc, DrawObjType type) {
    comp_pool_init();

    if (g_comp_pool_id == INVALID_POOL_ID) return INVALID_DRAW_ID;

    DrawObj_Global_ID obj_id = draw_obj_pool_alloc(g_comp_pool_id);
    if (obj_id == INVALID_DRAW_ID) return INVALID_DRAW_ID;

    comp_obj* obj = (comp_obj*)draw_obj_pool_get(obj_id);
    if (!obj) {
        printf("ERROR: Func: create_comp_obj. draw_obj_pool_get failed. g_comp_pool_id is %u.\n", g_comp_pool_id);
        draw_obj_pool_free(obj_id);         //释放失败的ID
        return INVALID_DRAW_ID;
    }

    draw_obj_init(obj_id, DRAW_OBJ_TYPE_COMP, free_comp_self);
    obj->custom_data = data;
    obj->freefunc = freefunc;

    //设置类型。检查type是否是可能有效的自定义组合类型
    if (type >= COMP_TYPE_START) { obj->custom_comp_type = type; }
    else { obj->custom_comp_type = DRAW_OBJ_TYPE_COMP; }

    return obj_id;
}

void comp_obj_set_custom_data(DrawObj_Global_ID obj, const void* data) {
    comp_obj* obj_ptr = (comp_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->custom_data = data;
}

void comp_obj_set_custom_comp_type(DrawObj_Global_ID obj, DrawObjType comp_type) {
    comp_obj* obj_ptr = (comp_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->custom_comp_type = comp_type;
}