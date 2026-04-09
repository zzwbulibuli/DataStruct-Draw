#include "layout_config.h"
#include "composite_type.h"
#include "layout_ds.h"
#include "layout_scene.h"
#include <stdbool.h>

#define MAX_LAYOUT_CONFIG_TYPE_NUMBER 20          //最大可配置类型数量
static have_init_config = false;
static struct {
    LayoutFunc func;
    LayoutSpec spec;            //布局规格配置
    bool is_config_valuable;    //标记配置是否有效
} layout_config_table[MAX_LAYOUT_CONFIG_TYPE_NUMBER] = { 0 };


//---------------------------------前置内部静态函数声明----------------------------------
//为指定类型的对象注册布局处理函数
static void layout_func_config(DrawObjType type, LayoutFunc func);

//注销指定类型对象的布局处理函数
static void layout_func_unconfig(DrawObjType type);


//--------------------------------外部接口函数----------------------------------------
void layout_config_init(void) {
    //初始化布局规格为无效
    for (int i = 0; i < MAX_LAYOUT_CONFIG_TYPE_NUMBER; i++) {
        layout_config_table[i].is_config_valuable = false;
    }

    //布局函数配置初始化
    layout_func_config(DRAW_OBJ_TYPE_SIMPLE_SHAPE, NULL);
    layout_func_config(DRAW_OBJ_TYPE_TEXT, NULL);
    layout_func_config(DRAW_OBJ_TYPE_COMP, NULL);
    layout_func_config(composite_type_get_DrawObjType(SVGCANVAS), layout_scene_horizontal);
    layout_func_config(composite_type_get_DrawObjType(SVGGROUP), layout_scene_vertical);
    layout_func_config(composite_type_get_DrawObjType(TREE), layout_ds_tree);
    layout_func_config(composite_type_get_DrawObjType(SEQUENCE), layout_ds_seq);

    have_init_config = true;
}

int layout_config_set_spec(DrawObjType type, const LayoutSpec* spec) {
    if (have_init_config == true && type >= 0 && type < MAX_LAYOUT_CONFIG_TYPE_NUMBER && spec) {
        if (layout_config_table[type].is_config_valuable == false) {
            memcpy(&layout_config_table[type].spec, spec, sizeof(LayoutSpec));
            layout_config_table[type].is_config_valuable = true;
            return 1;
        }
        else { return 0; }
    }
    return -1;
}

int layout_config_update_spec(DrawObjType type, const LayoutSpec* spec) {
    if (have_init_config == true && type >= 0 && type < MAX_LAYOUT_CONFIG_TYPE_NUMBER && !spec) {
        memcpy(&layout_config_table[type].spec, spec, sizeof(LayoutSpec));
        layout_config_table[type].is_config_valuable = true;
        return 1;
    }
    return -1;
}

LayoutFunc layout_config_get_func(DrawObjType type) {
    if (have_init_config == true && type >= 0 && type < MAX_LAYOUT_CONFIG_TYPE_NUMBER) {
        return layout_config_table[type].func;
    }
    return NULL;
}

const LayoutSpec* layout_config_get_spec(DrawObjType type) {
    if (have_init_config == true && type >= 0 && type < MAX_LAYOUT_CONFIG_TYPE_NUMBER) {
        if (layout_config_table[type].is_config_valuable == true) {
            return &layout_config_table[type].spec;
        }
    }
    return NULL;
}


//--------------------------------内部使用函数----------------------------------------
static void layout_func_config(DrawObjType type, LayoutFunc func) {
    if (type >= 0 && type < MAX_LAYOUT_CONFIG_TYPE_NUMBER) {
        layout_config_table[type].func = func;
    }
}

static int layout_unregister(DrawObjType type) {
    if (type >= 0 && type < MAX_LAYOUT_CONFIG_TYPE_NUMBER) {
        layout_config_table[type].func = NULL;
    }
}