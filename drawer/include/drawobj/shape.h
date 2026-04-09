#ifndef SHAPE_H
#define SHAPE_H

#include "draw_obj_internal.h"
#include <stdbool.h>

//点
typedef struct {
    float x, y;
} Point;

//shape类型的元数据声明
enum ShapeType {
    SHA_TYPE_RECT,
    SHA_TYPE_CIRCLE,
    SHA_TYPE_LINE,              //指向类型
    SHA_TYPE_DOTTED_LINE,       //虚线类型
    SHA_TYPE_ARROW,             //箭头类型
    SHA_TYPE_TRIANGLE,          //三角类型
};                  //声明枚举，描述形状的具体类型
typedef struct {
    DrawObj basedata;
    enum ShapeType type;
    float rotate_angle;         //旋转的角度。注意，shape的结构描述信息不随旋转角度变化而变化。旋转角是面向渲染后端的
    bool is_solid;              //是否是实心（暂时用不上）
} simple_shape_obj;     //基本形状类型的绘制对象

//设置元数据信息的函数接口
void simple_shape_set_rotate(DrawObj_Global_ID obj, float angle);
void simple_shape_set_is_solid(DrawObj_Global_ID obj, bool is_solid);


//矩形
typedef struct {
    float x, y, width, height;
} Rect;
typedef struct {
    simple_shape_obj base;
    Rect rect_shape;    //描述矩形的形状。其中的x和y是相对包围盒原点（左上角）的相对坐标，由布局模块设置。长宽创建矩形对象时设置
} simple_shape_rect;


//指向与箭头
typedef struct {
    simple_shape_obj base;
    Point start, end;                           //直线的起点和终点，坐标是相对于包围盒原点的相对坐标
    DrawObj_Global_ID connect_A, connect_B;     //直线所连接的两个对象
} simple_shape_line;
typedef struct {
    simple_shape_obj base;
    Point start, end;
    DrawObj_Global_ID connect_A, connect_B;
} simple_shape_arrow;


//圆形
typedef struct {
    simple_shape_obj base;
    Point centre;       //圆心，坐标是相对于包围盒原点的相对坐标
    float radius;       //半径
} simple_shape_circle;


typedef struct {
    simple_shape_obj base;
    Point a, b, c;      //三角形的三个顶点，坐标是相对于包围盒原点的相对坐标
} simple_shape_triangle;


//内部计算形状类的结构体的最大大小使用
typedef union {
    simple_shape_rect     rect;
    simple_shape_circle   circle;
    simple_shape_line     line;
    simple_shape_arrow    arrow;
    simple_shape_triangle triangle;
} shape_union;


void simple_shape_set_rect(DrawObj_Global_ID obj, Rect rect_shape);
void simple_shape_set_circle(DrawObj_Global_ID obj, float radius);
void simple_shape_set_circle_centre(DrawObj_Global_ID obj, Point centre);
void simple_shape_set_line_points(DrawObj_Global_ID obj, Point start, Point end);
void simple_shape_set_line_connect(DrawObj_Global_ID obj, DrawObj_Global_ID connect_A, DrawObj_Global_ID connect_B);
void simple_shape_set_arrow_points(DrawObj_Global_ID obj, Point start, Point end);
void simple_shape_set_arrow_connect(DrawObj_Global_ID obj, DrawObj_Global_ID connect_A, DrawObj_Global_ID connect_B);
void simple_shape_set_triangle_points(DrawObj_Global_ID obj, Point a, Point b, Point c);


DrawObj_Global_ID create_simple_shape_obj(enum ShapeType type);
enum ShapeType simple_shape_get_type(DrawObj_Global_ID obj);
void free_simple_shape_obj(DrawObj_Global_ID obj);


#endif