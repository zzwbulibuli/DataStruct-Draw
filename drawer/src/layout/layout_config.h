#ifndef LAYOUT_CONFIG_H
#define LAYOUT_CONFIG_H

#include "draw_utils.h"

/*
    通过该模块来为配置不同对象类型的布局函数
*/

////--------------------------------布局函数统一签名----------------------------
typedef void (*LayoutFunc)(DrawObj_Global_ID obj);


//----------------------------------布局规格描述信息-----------------------------
typedef enum {
    LAYOUT_H_ALIGN_LEFT,        //左/上
    LAYOUT_H_ALIGN_CENTER,      //居中
    LAYOUT_H_ALIGN_RIGHT        //右/下
} LayoutHAlign;
typedef enum {
    LAYOUT_V_ALIGN_TOP,
    LAYOUT_V_ALIGN_MIDDLE,
    LAYOUT_V_ALIGN_BOTTOM
} LayoutVAlign;
//布局配置，由调用方创建
typedef struct {
    float padding_left;             //容器内边距：左
    float padding_right;            //容器内边距：右
    float padding_top;              //容器内边距：上
    float padding_bottom;           //容器内边距：下
    float item_h_gap;               //水平间距
    float item_v_gap;               //垂直间距
    LayoutHAlign horizon_align;     //水平对齐
    LayoutVAlign vertical_align;    //垂直对齐
} LayoutSpec;


//------------------------------------布局注册接口-------------------------------
//初始化配置
void layout_config_init(void);

/**
 *@brief 设置布局规格
 */
int layout_config_set_spec(DrawObjType type, const LayoutSpec* spec);

/**
 *@brief 更新布局规格
 */
int layout_config_update_spec(DrawObjType type, const LayoutSpec* spec);




//-----------------------------------获取配置信息--------------------------------
/**
 *@brief 根据类型来获取相应的布局处理函数
 */
LayoutFunc layout_config_get_func(DrawObjType type);

/**
 *@brief 根据类型来获取相应的布局规格
 */
const LayoutSpec* layout_config_get_spec(DrawObjType type);

#endif  //LAYOUT_CONFIG_H