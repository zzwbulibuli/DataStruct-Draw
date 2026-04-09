#ifndef SVG_GENERATOR_H
#define SVG_GENERATOR_H

#include <stdbool.h>
#include "draw_utils.h"

/**
 * @brief 初始化SVG生成器
 * @return 初始化成功返回true，失败返回false
 */
bool init_svg_generator(void);

/**
 * @brief 为指定画布生成SVG代码
 * @param canvas_id 画布对象的全局ID
 * @return 生成的SVG代码缓冲区首地址，失败返回NULL
 * @note 生成的SVG代码存储在内部静态缓冲区中，下次调用会覆盖
 */
char* svg_render_for_canvas(DrawObj_Global_ID canvas_id);

//释放SVG代码缓冲区
void free_svg_buffer(char* buf);

#endif // !SVG_GENERATOR_H