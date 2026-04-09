#include "svg_generator.h"
#include "composite_type.h"
#include "layout.h"
#include "vector.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

//静态缓冲区
#define SVG_BUF_SIZE 16324
static char svg_buf[SVG_BUF_SIZE];

static int buf_pos;             //写入位置
static bool have_init = false;  //是否已经初始化

//-----------------------------------------静态函数前置声明-----------------------------------------
//工具函数
static void svg_printf(const char* fmt, ...);
//递归渲染主函数
static void svg_render_group_recur(DrawObj_Global_ID obj_id, float parent_abs_x, float parent_abs_y);
//形状渲染函数
static void svg_render_rect(const simple_shape_rect* rect, float obj_abs_x, float obj_abs_y, float rot, float cx, float cy);
static void svg_render_circle(const simple_shape_circle* circle, float obj_abs_x, float obj_abs_y, float rot, float cx, float cy);
static void svg_render_line(const simple_shape_line* line, float obj_abs_x, float obj_abs_y);
static void svg_render_dotted_line(const simple_shape_line* line, float obj_abs_x, float obj_abs_y);
static void svg_render_arrow(const simple_shape_arrow* arrow, float obj_abs_x, float obj_abs_y);
static void svg_render_triangle(const simple_shape_triangle* tri, float obj_abs_x, float obj_abs_y, float rot, float cx, float cy);
//文字渲染函数
static void svg_render_text(const text_obj* text, float obj_abs_x, float obj_abs_y);


//-----------------------------------------对外接口函数----------------------------------------
bool init_svg_generator(void) {
    //清空缓冲区
    memset(svg_buf, 0, SVG_BUF_SIZE);
    buf_pos = 0;

    if (have_init == true) { return true; }

    //设置布局规格
    layout_config_init();
    LayoutSpec spec_for_svgcanvas = {
        .padding_left = 20.0f,                  //左内边距
        .padding_right = 20.0f,                 //右内边距
        .padding_top = 20.0f,                   //上内边距
        .padding_bottom = 20.0f,                //下内边距
        .item_h_gap = 30.0f,                    //水平组间距（Canvas的各个组的横向排列间距）
        .item_v_gap = 0.0f,                     //水平布局无需垂直间距
        .horizon_align = LAYOUT_H_ALIGN_LEFT,   //水平左排
        .vertical_align = LAYOUT_V_ALIGN_MIDDLE //垂直居中
    };
    LayoutSpec spec_for_svggroup = (LayoutSpec){
        .padding_left = 15.0f,                  //左内边距
        .padding_right = 15.0f,                 //右内边距
        .padding_top = 15.0f,                   //上内边距
        .padding_bottom = 15.0f,                //下内边距
        .item_h_gap = 0.0f,                     //水平组间距（Canvas的各个组的横向排列间距）
        .item_v_gap = 20.0f,                    //水平布局无需垂直间距
        .horizon_align = LAYOUT_H_ALIGN_CENTER, //水平左排
        .vertical_align = LAYOUT_V_ALIGN_TOP    //垂直居中
    };
    DrawObjType svgcanvas_type = composite_type_get_DrawObjType(SVGCANVAS);
    DrawObjType svggroup_type = composite_type_get_DrawObjType(SVGGROUP);
    layout_config_set_spec(svgcanvas_type, &spec_for_svgcanvas);
    layout_config_set_spec(svggroup_type, &spec_for_svggroup);

    have_init = true;
    return true;
}

void free_svg_buffer(char* buf) {
    return;     //静态内存实现缓冲区，暂时无需释放。以后改用动态内存分配再实现
}

char* svg_render_for_canvas(DrawObj_Global_ID canvas_id) {
     DrawObj* canvas = draw_obj_get_const(canvas_id);
    if (!canvas || have_init == false) return NULL;

    layout(canvas_id);      //先执行布局
    buf_pos = 0;            //重置缓冲区

    //生成SVG头部
    svg_printf("<svg width=\"%.1f\" height=\"%.1f\" xmlns=\"http://www.w3.org/2000/svg\">\n",
        canvas->area.width, canvas->area.height);

    //渲染所有子对象
    int child_cnt = vector_get_size(&canvas->children);
    for (int i = 0; i < child_cnt; i++) {
        DrawObj_Global_ID* child = (DrawObj_Global_ID*)vector_get_elem(&canvas->children, i);
        if (child) {
            svg_render_group_recur(*child, 0.0f, 0.0f);     //生成组的svg代码
        }
    }
    svg_printf("</svg>");               //闭合SVG标签
    return svg_buf;
}



//--------------------------------内部工具函数-----------------------------------
//安全拼接字符串到SVG缓冲区
static void svg_printf(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int len = vsnprintf(svg_buf + buf_pos, SVG_BUF_SIZE - buf_pos, fmt, ap);
    va_end(ap);

    if (len > 0) buf_pos += len;
}

//为每组生成svg代码
static void svg_render_group_recur(DrawObj_Global_ID obj_id, float parent_abs_x, float parent_abs_y) {
    const DrawObj* obj = draw_obj_get_const(obj_id);
    if (!obj || obj->is_invisible) return;

    //绝对坐标计算
    const float obj_abs_x = parent_abs_x + obj->transform.x;
    const float obj_abs_y = parent_abs_y + obj->transform.y;

    DrawObjType type = obj->drawobj_type;
    DrawObjType comp_type = draw_obj_get_type(obj_id);
    DrawObjType svggroup_type = composite_type_get_DrawObjType(SVGGROUP);

    //是组合类型的对象。如果没有子对象，不会进入递归，直接返回
    if (type == DRAW_OBJ_TYPE_COMP) {
        int child_cnt = vector_get_size(&obj->children);

        //是svggroup类型
        if (comp_type == svggroup_type) {
            svg_printf("<g transform=\"translate(%.1f, %.1f)\">\n", obj_abs_x, obj_abs_y);
            //给组加方框（边框）
            svg_printf("<rect x=\"0\" y=\"0\" width=\"%.1f\" height=\"%.1f\" "
                "fill=\"none\" stroke=\"#ff0000\" stroke-width=\"1\"/>\n",
                obj->area.width, obj->area.height);

            //循环处理组内对象
            for (int i = 0; i < child_cnt; i++) {
                DrawObj_Global_ID* child = (DrawObj_Global_ID*)vector_get_elem(&obj->children, i);
                if (child) {
                    svg_render_group_recur(*child, 0.0f, 0.0f);     //传递的父绝对坐标应该是0
                }
            }
            svg_printf("</g>\n");
        }
        else {      //对象不是svggroup类型
            for (int i = 0; i < child_cnt; i++) {
                DrawObj_Global_ID* child = (DrawObj_Global_ID*)vector_get_elem(&obj->children, i);
                if (child) {    
                    svg_render_group_recur(*child, obj_abs_x, obj_abs_y);   //传递的父绝对坐标应该是父对象的绝对坐标
                }
            }
        }
        return;                 
    }

    //形状对象
    if (type == DRAW_OBJ_TYPE_SIMPLE_SHAPE) {
        const simple_shape_obj* shape = (const simple_shape_obj*)obj;
        float rot = shape->rotate_angle;
        float centre_x = obj_abs_x + obj->area.width / 2;
        float centre_y = obj_abs_y + obj->area.height / 2;

        switch (shape->type) {
            case SHA_TYPE_RECT:
                svg_render_rect((const simple_shape_rect*)shape, obj_abs_x, obj_abs_y, rot, centre_x, centre_y);
                break;
            case SHA_TYPE_CIRCLE:
                svg_render_circle((const simple_shape_circle*)shape, obj_abs_x, obj_abs_y, rot, centre_x, centre_y);
                break;
            case SHA_TYPE_LINE:
                svg_render_line((const simple_shape_line*)shape, obj_abs_x, obj_abs_y);
                break;
            case SHA_TYPE_DOTTED_LINE:
                svg_render_dotted_line((const simple_shape_line*)shape, obj_abs_x, obj_abs_y);
                break;
            case SHA_TYPE_ARROW:
                svg_render_arrow((const simple_shape_arrow*)shape, obj_abs_x, obj_abs_y);
                break;
            case SHA_TYPE_TRIANGLE:
                svg_render_triangle((const simple_shape_triangle*)shape, obj_abs_x, obj_abs_y, rot, centre_x, centre_y);
                break;
            default: break;
        }
        return;
    }

    //文字对象
    if (type == DRAW_OBJ_TYPE_TEXT) {
        svg_render_text((const text_obj*)obj, obj_abs_x, obj_abs_y);
    }
}



//-----------------------------------独立形状渲染函数-----------------------------------
//矩形
static void svg_render_rect(const simple_shape_rect* rect, float obj_abs_x, float obj_abs_y, float rot, float cx, float cy) {
    if (rot != 0) {
        svg_printf("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"#ffffff\" "
            "stroke = \"#000000\" stroke-width=\"1\" transform=\"rotate(%.1f, %.1f, %.1f)\"/>\n",
            obj_abs_x + rect->rect_shape.x,
            obj_abs_y + rect->rect_shape.y,
            rect->rect_shape.width,
            rect->rect_shape.height,
            rot, cx, cy);
    }
    else {
        svg_printf("<rect x=\"%.1f\" y=\"%.1f\" width=\"%.1f\" height=\"%.1f\" fill=\"#ffffff\" stroke=\"#000000\" stroke-width=\"1\"/>\n",
            obj_abs_x + rect->rect_shape.x,
            obj_abs_y + rect->rect_shape.y,
            rect->rect_shape.width,
            rect->rect_shape.height);
    }

    //为形状的子对象生成svg
    Vector* children = &rect->base.basedata.children;
    int child_cnt = vector_get_size(children);
    for (int i = 0; i < child_cnt; i++) {
        DrawObj_Global_ID* child = (DrawObj_Global_ID*)vector_get_elem(children, i);
        if (child) {
            svg_render_group_recur(*child, obj_abs_x, obj_abs_y);      //递归处理组内对象
        }
    }
}

//圆形
static void svg_render_circle(const simple_shape_circle* circle, float obj_abs_x, float obj_abs_y, float rot, float cx, float cy) {
    float centre_x_abs = obj_abs_x + circle->centre.x;
    float centre_y_abs = obj_abs_y + circle->centre.y;
    if (rot != 0) {
        svg_printf("<circle cx=\"%.1f\" cy=\"%.1f\" r=\"%.1f\" fill=\"#ffffff\" "
            "stroke=\"#000000\" stroke-width=\"1\" transform=\"rotate(%.1f, %.1f, %.1f)\"/>\n",
            centre_x_abs, centre_y_abs, circle->radius, rot, cx, cy);
    }
    else {
        svg_printf("<circle cx=\"%.1f\" cy=\"%.1f\" r=\"%.1f\" fill=\"#ffffff\" stroke=\"#000000\" stroke-width=\"1\"/>\n",
            centre_x_abs, centre_y_abs, circle->radius);
    }

    //为形状的子对象生成svg
    Vector* children = &circle->base.basedata.children;
    int child_cnt = vector_get_size(children);
    for (int i = 0; i < child_cnt; i++) {
        DrawObj_Global_ID* child = (DrawObj_Global_ID*)vector_get_elem(children, i);
        if (child) {
            svg_render_group_recur(*child, obj_abs_x, obj_abs_y);      //递归处理组内对象
        }
    }
}

//直线
static void svg_render_line(const simple_shape_line* line, float obj_abs_x, float obj_abs_y) {
    float x1 = obj_abs_x + line->start.x;
    float y1 = obj_abs_y + line->start.y;
    float x2 = obj_abs_x + line->end.x;
    float y2 = obj_abs_y + line->end.y;
    svg_printf("<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#000000\" stroke-width=\"1\"/>\n",
        x1, y1, x2, y2);
}

//虚线
static void svg_render_dotted_line(const simple_shape_line* line, float obj_abs_x, float obj_abs_y) {
    float x1 = obj_abs_x + line->start.x;
    float y1 = obj_abs_y + line->start.y;
    float x2 = obj_abs_x + line->end.x;
    float y2 = obj_abs_y + line->end.y;
    svg_printf("<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#000000\" stroke-width=\"1\" stroke-dasharray=\"5,3\"/>\n",
        x1, y1, x2, y2);
}

//箭头
static void svg_render_arrow(const simple_shape_arrow* arrow, float obj_abs_x, float obj_abs_y) {
    static bool arrow_def = false;      //是否定义箭头类型
    if (!arrow_def) {
        svg_printf("<defs><marker id=\"arrow\" markerWidth=\"6\" markerHeight=\"4\" refX=\"6\" "
            "refY=\"2\" orient=\"auto\"><polygon points=\"0 0, 6 2, 0 4\" fill=\"#000000\"/></marker></defs>");
        arrow_def = true;
    }

    float x1 = obj_abs_x + arrow->start.x;
    float y1 = obj_abs_y + arrow->start.y;
    float x2 = obj_abs_x + arrow->end.x;
    float y2 = obj_abs_y + arrow->end.y;
    svg_printf("<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#000000\" stroke-width=\"1\" marker-end=\"url(#arrow)\"/>\n",
        x1, y1, x2, y2);
}

//三角形
static void svg_render_triangle(const simple_shape_triangle* tri, float obj_abs_x, float obj_abs_y, float rot, float cx, float cy) {
    float ax = obj_abs_x + tri->a.x, ay = obj_abs_y + tri->a.y;
    float bx = obj_abs_x + tri->b.x, by = obj_abs_y + tri->b.y;
    float cx_p = obj_abs_x + tri->c.x, cy_p = obj_abs_y + tri->c.y;

    if (rot != 0) {
        svg_printf("<polygon points=\"%.1f,%.1f %.1f,%.1f %.1f,%.1f\" fill=\"#ffffff\" "
            "stroke=\"#000000\" stroke-width=\"1\" transform=\"rotate(%.1f, %.1f, %.1f)\"/>\n",
            ax, ay, bx, by, cx_p, cy_p, rot, cx, cy);
    }
    else {
        svg_printf("<polygon points=\"%.1f,%.1f %.1f,%.1f %.1f,%.1f\" fill=\"#ffffff\" stroke=\"#000000\" stroke-width=\"1\"/>\n",
            ax, ay, bx, by, cx_p, cy_p);
    }
}

//文字
static void svg_render_text(const text_obj* text, float obj_abs_x, float obj_abs_y) {
    float text_width = text->basedata.area.width;
    float text_height = text->basedata.area.height;

    float text_center_x_offset = text_width / 2.0f;
    float text_center_y_offset = text_height / 2.0f;

    float svg_text_x = obj_abs_x + text_center_x_offset;
    float svg_text_y = obj_abs_y + text_center_y_offset;

    const char* anchor = "middle";
    switch (text->align) {
        case ALIGN_LEFT:    anchor = "start"; break;
        case ALIGN_RIGHT:   anchor = "end"; break;
        default:            anchor = "middle"; break;
    }

    svg_printf("<text x=\"%.1f\" y=\"%.1f\" font-size=\"%.1fpx\" text-anchor=\"%s\" "
        "dominant-baseline=\"middle\" fill=\"#000000\">%s</text>\n",
        svg_text_x, svg_text_y, text->font_size, anchor, text->str ? text->str : "");
}   