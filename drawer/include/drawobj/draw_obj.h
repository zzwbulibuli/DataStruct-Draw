#ifndef DRAW_OBJ_H
#define DRAW_OBJ_H

#include "vector.h"
#include <stdbool.h>
#include <stdint.h>

//全局ID定义：低56位为池返回的句柄，高8位为池ID。池的头文件不在本头文件中包含
typedef uint64_t DrawObj_Global_ID;
#define INVALID_DRAW_ID  ((DrawObj_Global_ID)0)

//包围盒的位置描述。包围盒的原点固定为左上角，左移包围盒的描述信息不需要坐标信息
typedef struct {
    float width, height;
} Bounding_Box;

//描述包围盒相对于父包围盒的变换
typedef struct {
    float x, y;                         //平移：对象包围盒的原点，相对父对象包围盒的原点，的偏移
    float scale_x, scale_y;             //伸缩：x和y方向的缩放系数。默认为1
    float pivot_x, pivot_y, rotateAngle;//旋转：旋转中心点的坐标（相对自身局部包围盒的左上角）
} Transform;

//枚举绘制对象的类型
typedef enum DrawObjType {
    DRAW_OBJ_TYPE_SIMPLE_SHAPE = 0,     //基本形状类型
    DRAW_OBJ_TYPE_TEXT,                 //文字类型
    DRAW_OBJ_TYPE_COMP,                 //组合类型（Composite），必须放在最后。绘制对象由多个绘制对象组合而成
} DrawObjType;
//前向声明
typedef struct DrawObj DrawObj;
//声明函数指针类型，从而让编译器能够检查静态调用
typedef void (*DrawObjFreeFunc)(DrawObj* obj);
//绘制对象基类信息
struct DrawObj {
    DrawObjType drawobj_type;
    bool is_dirty;                      //脏标记，被标记为真的，就需要重新布局
    bool is_invisible;                  //是否可见，被标记为真的为不可见
    Bounding_Box area;                  //对象的包围盒
    Transform transform;                //相对父包围盒的变换
    DrawObj_Global_ID parent;           //父对象
    Vector children;                    //子对象数组，元素类型：DrawObj_Global_ID
    DrawObjFreeFunc free_self;          //仅释放对象中该类型的派生数据的回调函数，因为不同类型对象的元数据释放方式不同
};

//获取对象的只读类型指针，调用方需要进一步使用const指针类型来强制转换为正确的派生对象指针类型
DrawObj* draw_obj_get_const(DrawObj_Global_ID obj);

//返回对象类型。如果不为comp类型，则直接返回drawobj_type。否则返回comp_obj中的注册类型
DrawObjType draw_obj_get_type(DrawObj_Global_ID obj);

//根据索引来返回子对象的ID
DrawObj_Global_ID draw_obj_get_child_ID(DrawObj_Global_ID parent_obj_id, int child_idx);

//返回对象的包围盒


//设置基类信息
void draw_obj_set_bounding_box(DrawObj_Global_ID obj, Bounding_Box area);
void draw_obj_set_transform(DrawObj_Global_ID obj, Transform tran);
void draw_obj_set_transform_coord(DrawObj_Global_ID obj, float x, float y);     //设置transform的平移坐标（obj对象的相对父对象包围盒左上角的平移坐标）
void draw_obj_set_parent(DrawObj_Global_ID obj, DrawObj_Global_ID parent);
void draw_obj_add_child(DrawObj_Global_ID parent, DrawObj_Global_ID child);
void draw_obj_remove_child(DrawObj_Global_ID parent, DrawObj_Global_ID child);
void draw_obj_set_dirty(DrawObj_Global_ID obj);                                 //标记为脏
void draw_obj_clear_dirty(DrawObj_Global_ID obj);                               //清理脏标记
void draw_obj_set_invisible(DrawObj_Global_ID obj);                             //标记为不可见
void draw_obj_set_visible(DrawObj_Global_ID obj);                               //标记为可见

#endif