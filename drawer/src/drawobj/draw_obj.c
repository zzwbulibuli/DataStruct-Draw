#include "draw_obj.h"
#include "draw_obj_internal.h"
#include "mem_utils.h"
#include "composite.h"
#include <stdlib.h>
#include <stdbool.h>  // 新增：支持bool类型（is_dirty字段）

//-------------------------------------面向外部的接口-----------------------------------
DrawObj* draw_obj_get_const(DrawObj_Global_ID obj) {
    return (const DrawObj*)draw_obj_pool_get(obj);
}

DrawObj_Global_ID draw_obj_get_child_ID(DrawObj_Global_ID parent_obj_id, int child_idx) {
    const DrawObj* parent_obj = (const DrawObj*)draw_obj_get_const(parent_obj_id);

    DrawObj_Global_ID* child_id_ptr = vector_get_elem((Vector*)&parent_obj->children, child_idx);
    if (!child_id_ptr || *child_id_ptr == INVALID_DRAW_ID) return INVALID_DRAW_ID;
    DrawObj_Global_ID child_id = *child_id_ptr;

    return child_id;
}

DrawObjType draw_obj_get_type(DrawObj_Global_ID obj) {
    const DrawObj* base = draw_obj_get_const(obj);
    if (base->drawobj_type != DRAW_OBJ_TYPE_COMP) { return base->drawobj_type; }
    const comp_obj* comp = (const comp_obj*)base;
    return comp->custom_comp_type;
}

//---------------------------------设置基类属性信息--------------------------------------
void draw_obj_set_bounding_box(DrawObj_Global_ID obj, Bounding_Box area) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->area = area;
    obj_ptr->is_dirty = true;
}

void draw_obj_set_transform(DrawObj_Global_ID obj, Transform tran) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->transform = tran;
    obj_ptr->is_dirty = true;
}

void draw_obj_set_transform_coord(DrawObj_Global_ID obj, float x, float y) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->transform.x = x;
    obj_ptr->transform.y = y;
}

void draw_obj_set_parent(DrawObj_Global_ID obj, DrawObj_Global_ID parent) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->parent == parent) return;

    if (obj_ptr->parent != INVALID_DRAW_ID) {
        draw_obj_remove_child(obj_ptr->parent, obj);
    }

    obj_ptr->parent = parent;                   //设置新父对象ID
    if (parent != INVALID_DRAW_ID) {
        draw_obj_add_child(parent, obj);        //加入新父对象
    }
    obj_ptr->is_dirty = true;
}

void draw_obj_add_child(DrawObj_Global_ID parent, DrawObj_Global_ID child) {
    DrawObj* parent_ptr = draw_obj_pool_get(parent);
    DrawObj* child_ptr = draw_obj_pool_get(child);
    if (!parent_ptr || !child_ptr) return;

    if (child_ptr->parent != INVALID_DRAW_ID) {             //先从原父对象移除
        draw_obj_remove_child(child_ptr->parent, child);
    }

    vector_push(&parent_ptr->children, &child);
    child_ptr->parent = parent;                             //设置父ID
    parent_ptr->is_dirty = true;                            //结构变化，标记脏数据
}

void draw_obj_remove_child(DrawObj_Global_ID parent, DrawObj_Global_ID child) {
    DrawObj* parent_ptr = draw_obj_pool_get(parent);
    DrawObj* child_ptr = draw_obj_pool_get(child);
    if (!parent_ptr || !child_ptr) return;

    int child_count = vector_get_size(&parent_ptr->children);
    for (int i = 0; i < child_count; i++) {                 //循环找子对象
        DrawObj_Global_ID cur_child_id = *(DrawObj_Global_ID*)vector_get_elem(&parent_ptr->children, i);
        if (cur_child_id == child) {
            vector_remove_elem(&parent_ptr->children, i);
            child_ptr->parent = INVALID_DRAW_ID;            //重置为无效ID
            parent_ptr->is_dirty = true;                    //结构变化，标记脏数据
            break;
        }
    }
}

void draw_obj_set_dirty(DrawObj_Global_ID obj) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->is_dirty = true;
}

void draw_obj_clear_dirty(DrawObj_Global_ID obj) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->is_dirty = false;
}

void draw_obj_set_invisible(DrawObj_Global_ID obj) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->is_invisible = true;
}

void draw_obj_set_visible(DrawObj_Global_ID obj) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->is_invisible = false;
}