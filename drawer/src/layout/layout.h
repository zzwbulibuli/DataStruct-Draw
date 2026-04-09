#ifndef LAYOUT_H
#define LAYOUT_H

#include "draw_utils.h"
#include "layout_config.h"

/*
    需要先配置好各个类型的对象的布局函数
*/

//布局，传入对象的ID，将该对象的transform坐标设置为0,0
void layout(DrawObj_Global_ID obj_root);

#endif  //LAYOUT_H