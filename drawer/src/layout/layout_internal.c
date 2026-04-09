#include "layout_internal.h"



#define TEXT_AUTO_WRAP 0

Bounding_Box set_text_obj_bounding_box(DrawObj_Global_ID text_id, float max_width, float max_height) {
    Bounding_Box bbox = { 0.0f, 0.0f };     //初始化：无效ID返回空包围盒
    if (text_id == INVALID_DRAW_ID) { return bbox; }

    const text_obj* text = (const text_obj*)draw_obj_get_const(text_id);
    if (!text || !text->str) { return bbox; }

    //基础参数
    const float font_size = text->font_size;
    const float char_width_coef = 0.6f;         //字符宽度系数
    const float line_height = 1.2f;             //行高系数
    const int str_len = strlen(text->str);

    //文字宽高估算
#if TEXT_AUTO_WRAP
    //未来扩展：自动换行逻辑
    //这里预留换行计算位置，未来直接实现
    //单行总宽度
    float total_width = str_len * font_size * char_width_coef;
    //计算行数、总高度（示例逻辑，未来填充）
    int lines = 1;
    float text_width = max_width;
    float text_height = lines * font_size * line_height;
#else
    //当前情况：单行不换行
    float text_width = str_len * font_size * char_width_coef;
    float text_height = font_size * line_height;
#endif

    //强制限制在最大范围内
    if (text_width > max_width)  text_width = max_width;
    if (text_height > max_height) text_height = max_height;

    bbox.width = text_width;
    bbox.height = text_height;
    draw_obj_set_bounding_box(text_id, bbox);
    return bbox;
}