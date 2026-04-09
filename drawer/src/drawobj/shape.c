#include "shape.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>


#define MAX_SIMPLE_SHAPE_OBJ_SIZE (sizeof(shape_union))         //池槽大小，这里取最大的结构体
#define SHAPE_OBJ_POOL_CAPACITY (256)                           //池容量


//定义回调函数：释放simple_shape派生类的动态内存（当前无动态内存，为空实现）
static void free_shape_self(DrawObj* obj) {
    return;
}

//更新shape的xxxxxxxxxxxxxx（可能不需要这个东西，而是通过标记dirty来让布局模块处理）
static void update_shape_area(simple_shape_obj* obj) {
    return;     //【保留】待实现
}



//----------------------------形状模块对象池管理----------------------------
static POOL_ID global_shape_pool_id = INVALID_POOL_ID;

//内部使用，初始化池子
static void shape_pool_init(void) {
    if (global_shape_pool_id == INVALID_POOL_ID) {
        global_shape_pool_id = draw_obj_pool_create(MAX_SIMPLE_SHAPE_OBJ_SIZE, SHAPE_OBJ_POOL_CAPACITY);
    }
    if (global_shape_pool_id == INVALID_POOL_ID) {
        printf("ERROR: Func: shape_pool_init(). draw_obj_pool_create filed.\n");
    }
}

//释放整个形状对象
void free_simple_shape_obj(DrawObj_Global_ID obj) {
    draw_obj_free_all(obj);   //完整释放所有对象，包括所有子对象
}

DrawObj_Global_ID create_simple_shape_obj(enum ShapeType type) {
    shape_pool_init();                  //懒加载初始化对象池
    if (global_shape_pool_id == INVALID_POOL_ID) { return INVALID_DRAW_ID; }

    //从池中分配对象，获取全局唯一ID
    DrawObj_Global_ID obj_id = draw_obj_pool_alloc(global_shape_pool_id);
    if (obj_id == INVALID_DRAW_ID) { return INVALID_DRAW_ID; }

    //获取 “对象的指针”
    simple_shape_obj* obj = (simple_shape_obj*)draw_obj_pool_get(obj_id);   //强制类型转换
    if (!obj) { return INVALID_DRAW_ID; }

    draw_obj_init(obj_id, DRAW_OBJ_TYPE_SIMPLE_SHAPE, free_shape_self);   //初始化基类信息（DrawObj结构体）
    obj->type = type;           //设置形状类型
    obj->rotate_angle = 0.0f;   //默认旋转角度为0
    obj->is_solid = false;      //默认非实心

    return obj_id;
}

enum ShapeType simple_shape_get_type(DrawObj_Global_ID obj) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    return obj_ptr->type;
}


//---------------------------- 设置基础属性------------------------------
void simple_shape_set_rotate(DrawObj_Global_ID obj, float angle) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr) return;

    int n = (int)((angle + 180.0f) / 360.0f);
    angle -= n * 360.0f;
    obj_ptr->rotate_angle = angle;
    update_shape_area(obj_ptr);             //【保留】旋转后坐标更新暂未实现
}

void simple_shape_set_is_solid(DrawObj_Global_ID obj, bool is_solid) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr) return;
    obj_ptr->is_solid = is_solid;
}

//--------------------------- 设置矩形 ------------------------------------
void simple_shape_set_rect(DrawObj_Global_ID obj, Rect rect_shape) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_RECT) return;

    simple_shape_rect* rect = (simple_shape_rect*)obj_ptr;
    rect->rect_shape = rect_shape;
    update_shape_area(obj_ptr);
}

//--------------------------- 设置圆形 ------------------------------------
void simple_shape_set_circle(DrawObj_Global_ID obj, float radius) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_CIRCLE) return;

    simple_shape_circle* circle = (simple_shape_circle*)obj_ptr;
    circle->radius = radius;
    update_shape_area(obj_ptr);
}

void simple_shape_set_circle_centre(DrawObj_Global_ID obj, Point centre) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_CIRCLE) return;

    simple_shape_circle* circle = (simple_shape_circle*)obj_ptr;
    circle->centre = centre;
    update_shape_area(obj_ptr);
}

//--------------------------- 设置直线 ------------------------------------
void simple_shape_set_line_points(DrawObj_Global_ID obj, Point start, Point end) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_LINE) return;

    simple_shape_line* line = (simple_shape_line*)obj_ptr;
    line->start = start;
    line->end = end;
    update_shape_area(obj_ptr);
}

void simple_shape_set_line_connect(DrawObj_Global_ID obj, DrawObj_Global_ID connect_A, DrawObj_Global_ID connect_B) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_LINE) return;

    simple_shape_line* line = (simple_shape_line*)obj_ptr;
    line->connect_A = connect_A;
    line->connect_B = connect_B;
}

//--------------------------- 设置箭头 ------------------------------------
void simple_shape_set_arrow_points(DrawObj_Global_ID obj, Point start, Point end) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_ARROW) return;

    simple_shape_arrow* arrow = (simple_shape_arrow*)obj_ptr;
    arrow->start = start;
    arrow->end = end;
    update_shape_area(obj_ptr);
}

void simple_shape_set_arrow_connect(DrawObj_Global_ID obj, DrawObj_Global_ID connect_A, DrawObj_Global_ID connect_B) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_ARROW) return;

    simple_shape_arrow* arrow = (simple_shape_arrow*)obj_ptr;
    arrow->connect_A = connect_A;
    arrow->connect_B = connect_B;
}


//---------------------------设置三角形------------------------------------
void simple_shape_set_triangle_points(DrawObj_Global_ID obj, Point a, Point b, Point c) {
    simple_shape_obj* obj_ptr = (simple_shape_obj*)draw_obj_pool_get(obj);
    if (!obj_ptr || obj_ptr->type != SHA_TYPE_TRIANGLE) return;

    simple_shape_triangle* triangle = (simple_shape_triangle*)obj_ptr;
    triangle->a = a;
    triangle->b = b;
    triangle->c = c;
    update_shape_area(obj_ptr);
}