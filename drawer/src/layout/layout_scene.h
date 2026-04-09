#ifndef LAYOUT_SCENE_H
#define LAYOUT_SCENE_H

#include "layout_internal.h"


//--------------------------------------场景布局接口-----------------------------------
/**
 * @brief 水平布局：容器内子元素从左到右排列
 * @param scene_id 对象ID
 * @param layout_config 布局配置参数(不能为空)
 * @note 该函数并不设置scene_id对象的transform坐标
 */
void layout_scene_horizontal(DrawObj_Global_ID scene_id);

/**
 * @brief 垂直布局：容器内子元素从上到下排列
 * @param scene_id 对象ID
 * @param layout_config 布局配置参数(不能为空)
 * @note 该函数并不设置scene_id对象的transform坐标
 */
void layout_scene_vertical(DrawObj_Global_ID scene_id);


#endif  //LAYOUT_SCENE_H