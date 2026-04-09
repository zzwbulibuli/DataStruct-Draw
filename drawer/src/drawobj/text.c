#include "text.h"
#include <stdlib.h>
#include <string.h>

#define TEXT_OBJ_POOL_CAPACITY (256)

//---------------------------------定义释放自身派生信息的回调函数-----------------------------
static void free_text_self(DrawObj* obj) {
    if (!obj) return;
    text_obj* text = (text_obj*)obj;
    if (text->str) {         //释放字符串
        free(text->str);
        text->str = NULL;
    }
}

//---------------------------------文本模块对象池管理（单个池子）-----------------------------
//静态池ID，仅内部使用
static POOL_ID g_text_pool_id = INVALID_POOL_ID;

//懒加载初始化文本对象池
static void text_pool_init(void) {
    if (g_text_pool_id == INVALID_POOL_ID) {
        //文本对象只有一种结构体，直接按自身大小创建池
        g_text_pool_id = draw_obj_pool_create(sizeof(text_obj), TEXT_OBJ_POOL_CAPACITY);
    }
}


//--------------------------------对外创建/释放函数--------------------------------------
void free_text_obj(DrawObj_Global_ID obj) {
    draw_obj_free_self(obj);
}

DrawObj_Global_ID create_text_obj(const char* str) {
    text_pool_init();       //懒加载初始化池
    if (g_text_pool_id == INVALID_POOL_ID) return INVALID_DRAW_ID;

    DrawObj_Global_ID obj_id = draw_obj_pool_alloc(g_text_pool_id); //从池分配对象，获取全局ID
    if (obj_id == INVALID_DRAW_ID) return INVALID_DRAW_ID;

    text_obj* obj = (text_obj*)draw_obj_pool_get(obj_id);           //获取对象指针
    if (!obj) return INVALID_DRAW_ID;
    draw_obj_init(obj_id, DRAW_OBJ_TYPE_TEXT, free_text_self);           //初始化基类DrawObj
    obj->align = ALIGN_CENTER;  // 默认居中对齐
    obj->str = NULL;
    if (str) {
        size_t len = strlen(str);
        obj->str = (char*)malloc(len + 1);
        CHECK_ALLOC(obj->str);
        strcpy(obj->str, str);
    }
    return obj_id;
}

void text_obj_set_str(DrawObj_Global_ID obj, const char* str) {
    text_obj* obj_ptr = (text_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr) return;

    if (obj_ptr->str) {
        free(obj_ptr->str);
        obj_ptr->str = NULL;
    }       //释放旧字符串

    if (str) {
        int str_len = strlen(str);
        obj_ptr->str = (char*)malloc((str_len + 1) * sizeof(char));
        CHECK_ALLOC(obj_ptr->str);
        strcpy(obj_ptr->str, str);
    }
    else { obj_ptr->str = NULL; }

    //这里可以重新计算文本尺寸并更新area（需要字体度量，暂留）
}

void text_obj_set_align(DrawObj_Global_ID obj, enum TextAlign align) {
    text_obj* obj_ptr = (text_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->align = align;
}

void text_obj_set_font_size(DrawObj_Global_ID obj, float font_size) {
    text_obj* obj_ptr = (text_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || font_size <= 0.0f) return;              //非法字号直接过滤
    obj_ptr->font_size = font_size;
}