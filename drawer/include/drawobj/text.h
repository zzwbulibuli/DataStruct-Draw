#ifndef TEXT_H
#define TEXT_H

#include "draw_obj_internal.h"

/*
    text类型默认不挂载子对象，各个函数中也并不检查是否被挂载子对象
*/

enum TextAlign {
    ALIGN_LEFT,     //左对齐
    ALIGN_CENTER,   //居中
    ALIGN_RIGHT     //右对齐
};
typedef struct {
    DrawObj basedata;
    char* str;
    enum TextAlign align;
    float font_size;    //文字字号，单位为逻辑像素
} text_obj;             //文字类型的绘制对象

void text_obj_set_str(DrawObj_Global_ID obj, const char* str);      //将str拷贝到obj->str上
void text_obj_set_align(DrawObj_Global_ID obj, enum TextAlign align);
void text_obj_set_font_size(DrawObj_Global_ID obj, float font_size);

void free_text_obj(DrawObj_Global_ID obj);
DrawObj_Global_ID create_text_obj(const char* str);

#endif