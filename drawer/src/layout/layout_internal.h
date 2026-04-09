#ifndef LAYOUT_INTERNAL_H
#define LAYOUT_INTERNAL_H

#include "stack_utils.h"
#include "queue_utils.h"
#include "draw_utils.h"
#include "layout_config.h"


//----------------------------------通用布局函数工具----------------------------------------
/**
 * @brief 文字对象包围盒计算（通用接口）
 * @param text_id 文字对象ID
 * @param max_width 最大宽度限制
 * @param max_height 最大高度限制
 * @return 计算完成的文字包围盒
 */
Bounding_Box set_text_obj_bounding_box(DrawObj_Global_ID text_id, float max_width, float max_height);


#endif  //LAYOUT_INTERNAL_H