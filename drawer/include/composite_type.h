#ifndef COMPOSITE_TYPE_H
#define COMPOSITE_TYPE_H

/*
    本模块负责往DrawObjType中注册一个自定义组合类型。DrawObj模块对本模块没有依赖
    composite_type_init内部使用composite模块提供的注册类型接口来注册一个类型
    枚举的自定义组合类型需要通过composite_type_get_DrawObjType来获得注册的DrawObjType类型才能够使用
*/

#include "composite.h"

#define COMPTYPE_NUMBER 4       //组合类型的个数
typedef enum {
    SVGCANVAS = 0,      //从0开始枚举
    SVGGROUP,
    SEQUENCE,
    TREE,
} CompType;             //枚举自定义组合类型

//初始化组合类型，使得CompType中配置的自定义组合类型有效
void composite_type_init(void);
//获取自定义组合类型的注册类型
DrawObjType composite_type_get_DrawObjType(CompType t);

#endif  //COMPOSITE_TYPE_H