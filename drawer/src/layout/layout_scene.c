#include "layout_scene.h"
#include <stdbool.h>

void layout_scene_horizontal(DrawObj_Global_ID scene_id) {
    DrawObjType scene_type = draw_obj_get_type(scene_id);                           //获取scene的类型
    const DrawObj* scene = (const DrawObj*)draw_obj_get_const(scene_id);
    if (!scene) {
        printf("ERROR: func: layout_scene_horizontal(). scene obj is NULL.\n");
        return;
    }
    if (scene->is_invisible || !scene->is_dirty) return;

    //获取布局规格信息
    const LayoutSpec* layout_config = layout_config_get_spec(scene_type);
    if (!layout_config) {
        printf("ERROR: func: layout_scene_horizontal(). layout config is NULL.\n");
        return;
    }

    //将结构体成员提取为局部变量，优化访问效率
    const float item_h_gap = layout_config->item_h_gap;
    const float padding_right = layout_config->padding_right;
    const float padding_top = layout_config->padding_top;
    const float padding_bottom = layout_config->padding_bottom;
    LayoutVAlign v_aligh = layout_config->vertical_align;

    int scene_child_cnt = vector_get_size(&scene->children);
    if (scene_child_cnt == 0) {                 //如果scene下没有子对象，直接返回
        draw_obj_clear_dirty(scene_id);
        return;
    }

    float cur_child_left_edge = layout_config->padding_left;    //当前子对象的包围盒左边沿在水平方向的相对坐标
    float max_child_height = 0.0f;                              //所有子对象的最大高度
    int visible_child_cnt = 0;                                  //可见子对象的个数

    //使用栈来暂存每个可见子对象的transform的平移坐标
    struct SubObj_Transform_Coord {
        DrawObj_Global_ID sub_obj_id;
        float sub_obj_height;
        float x, y;
    };
    Stack subobj_stack;
    stack_init(&subobj_stack, sizeof(struct SubObj_Transform_Coord));

    //循环处理每个子对象的布局。以后可能将对子对象分派调用布局函数封装为一个函数
    for (int i = 0; i < scene_child_cnt; i++) {
        //获取子对象ID
        DrawObj_Global_ID* sub_obj_id_ptr = (DrawObj_Global_ID*)vector_get_elem(&scene->children, i);
        if (!sub_obj_id_ptr) {
            printf("ERROR: func: layout_scene_horizontal(). vector elem NULL, index:%d.\n", i);
            continue;
        }
        if (*sub_obj_id_ptr == INVALID_DRAW_ID) {
            printf("ERROR: func: layout_scene_horizontal(). invalid draw id, index:%d.\n", i);
            continue;
        }
        DrawObj_Global_ID sub_obj_id = *sub_obj_id_ptr;

        DrawObjType sub_obj_type = draw_obj_get_type(sub_obj_id);           //获取子对象类型
        const DrawObj* sub_obj = draw_obj_get_const(sub_obj_id);
        if (!sub_obj) {
            printf("ERROR: func: layout_scene_horizontal(). sub obj NULL, id:%llu.\n", sub_obj_id);
            continue;
        }
        if (sub_obj->is_invisible) { continue; }                //跳过不可见类型

        LayoutFunc sub_obj_layout_func = layout_config_get_func(sub_obj_type);     //获取处理子对象的布局函数
        if (sub_obj_layout_func) {
            sub_obj_layout_func(sub_obj_id);    //布局子对象
        }
        else {
            draw_obj_set_visible(sub_obj_id);        //没有注册函数，跳过该子对象，并设置为不可见
        }

        //将当前子对象压栈
        struct SubObj_Transform_Coord transform_coord;
        transform_coord.sub_obj_id = sub_obj_id;
        transform_coord.sub_obj_height = sub_obj->area.height;
        transform_coord.x = cur_child_left_edge;
        transform_coord.y = 0;                      //暂留，后续弹栈时计算
        stack_push(&subobj_stack, &transform_coord);

        cur_child_left_edge += sub_obj->area.width + item_h_gap;     //累积子对象宽度和子对象间距
        max_child_height = max_child_height > sub_obj->area.height ? max_child_height : sub_obj->area.height;   //更新子对象最大高度
        visible_child_cnt++;
    }

    Bounding_Box scene_bbox;
    //包围盒的宽度
    scene_bbox.width = padding_right + cur_child_left_edge - item_h_gap;    //循环中多累加了一次item_h_gap，需要减去
    //包围盒的高度
    scene_bbox.height = padding_top + max_child_height + padding_bottom;
    draw_obj_set_bounding_box(scene_id, scene_bbox);      //设置包围盒

    //设置可见子对象的transform的y坐标
    for (int i = 0; i < visible_child_cnt; i++) {
        struct SubObj_Transform_Coord transform_coord;
        stack_pop(&subobj_stack, &transform_coord);

        switch (v_aligh) {
            case LAYOUT_V_ALIGN_TOP:
                transform_coord.y = padding_top;
                break;
            case LAYOUT_V_ALIGN_MIDDLE:
                transform_coord.y = (scene_bbox.height - transform_coord.sub_obj_height) / 2.0f;
                break;
            case LAYOUT_V_ALIGN_BOTTOM:
                transform_coord.y = scene_bbox.height - transform_coord.sub_obj_height - padding_bottom;
                break;
            default:
                break;
        }
        draw_obj_set_transform_coord(transform_coord.sub_obj_id, transform_coord.x, transform_coord.y);
    }
    stack_destroy(&subobj_stack);
    draw_obj_clear_dirty(scene_id);
}

void layout_scene_vertical(DrawObj_Global_ID scene_id) {
    DrawObjType scene_type = draw_obj_get_type(scene_id);                           //获取scene的类型
    const DrawObj* scene = (const DrawObj*)draw_obj_get_const(scene_id);
    if (!scene) {
        printf("ERROR: func: layout_scene_vertical(). scene obj is NULL.\n");
        return;
    }
    if (scene->is_invisible || !scene->is_dirty) return;

    //获取布局规格信息
    const LayoutSpec* layout_config = layout_config_get_spec(scene_type);
    if (!layout_config) {
        printf("ERROR: func: layout_scene_vertical(). layout config is NULL.\n");
        return;
    }

    //将结构体成员提取为局部变量，优化访问效率
    const float item_v_gap = layout_config->item_v_gap;
    const float padding_left = layout_config->padding_left;
    const float padding_right = layout_config->padding_right;
    const float padding_top = layout_config->padding_top;
    const float padding_bottom = layout_config->padding_bottom;
    LayoutHAlign h_align = layout_config->horizon_align;

    int scene_child_cnt = vector_get_size(&scene->children);
    if (scene_child_cnt == 0) {                 //如果scene下没有子对象，直接返回
        draw_obj_clear_dirty(scene_id);
        return;
    }

    float cur_child_top_edge = padding_top;     //当前子对象的包围盒上边沿在垂直方向的相对坐标
    float max_child_width = 0.0f;               //所有子对象的最大宽度
    int visible_child_cnt = 0;                  //可见子对象的个数

    //使用栈来暂存每个可见子对象的transform的平移坐标
    struct SubObj_Transform_Coord {
        DrawObj_Global_ID sub_obj_id;
        float sub_obj_width;
        float x, y;
    };
    Stack subobj_stack;
    stack_init(&subobj_stack, sizeof(struct SubObj_Transform_Coord));

    //单次遍历完成所有操作
    for (int i = 0; i < scene_child_cnt; i++) {
        //获取子对象ID
        DrawObj_Global_ID* sub_obj_id_ptr = (DrawObj_Global_ID*)vector_get_elem(&scene->children, i);
        if (!sub_obj_id_ptr) {
            printf("ERROR: func: layout_scene_vertical(). vector elem NULL, index:%d.\n", i);
            continue;
        }
        if (*sub_obj_id_ptr == INVALID_DRAW_ID) {
            printf("ERROR: func: layout_scene_vertical(). invalid draw id, index:%d.\n", i);
            continue;
        }
        DrawObj_Global_ID sub_obj_id = *sub_obj_id_ptr;

        const DrawObj* sub_obj = draw_obj_get_const(sub_obj_id);
        if (!sub_obj) {
            printf("ERROR: func: layout_scene_vertical(). sub obj NULL, id:%llu.\n", sub_obj_id);
            continue;
        }
        if (sub_obj->is_invisible) { continue; }                // 跳过不可见类型

        //获取并执行子对象布局函数
        LayoutFunc sub_obj_layout_func = layout_config_get_func(draw_obj_get_type(sub_obj_id));
        if (sub_obj_layout_func) {
            sub_obj_layout_func(sub_obj_id);    //布局子对象
        }
        else {
            draw_obj_set_invisible(sub_obj_id); //无布局函数，标记为不可见
            continue;
        }

        //将当前子对象压栈（暂存坐标，后续统一设置）
        struct SubObj_Transform_Coord transform_coord;
        transform_coord.sub_obj_id = sub_obj_id;
        transform_coord.sub_obj_width = sub_obj->area.width;
        transform_coord.y = cur_child_top_edge;
        transform_coord.x = 0;                      //暂留，后续弹栈时计算
        stack_push(&subobj_stack, &transform_coord);

        //累积子对象高度和子对象间距
        cur_child_top_edge += sub_obj->area.height + item_v_gap;
        //更新子对象最大宽度
        max_child_width = max_child_width > sub_obj->area.width ? max_child_width : sub_obj->area.width;
        visible_child_cnt++;
    }

    Bounding_Box scene_bbox;
    //包围盒的高度：循环中多累加了一次item_v_gap，需要减去
    scene_bbox.height = cur_child_top_edge - item_v_gap + padding_bottom;
    //包围盒的宽度：最大子宽度 + 左右内边距
    scene_bbox.width = padding_left + max_child_width + padding_right;
    draw_obj_set_bounding_box(scene_id, scene_bbox);      //设置scene自身包围盒

    //设置可见子对象的transform坐标
    for (int i = 0; i < visible_child_cnt; i++) {
        struct SubObj_Transform_Coord transform_coord;
        stack_pop(&subobj_stack, &transform_coord);

        switch (h_align) {
            case LAYOUT_H_ALIGN_LEFT:
                transform_coord.x = padding_left;
                break;
            case LAYOUT_H_ALIGN_CENTER:
                transform_coord.x = (scene_bbox.width - transform_coord.sub_obj_width) / 2.0f;
                break;
            case LAYOUT_H_ALIGN_RIGHT:
                transform_coord.x = scene_bbox.width - padding_right - transform_coord.sub_obj_width;
                break;
            default:
                transform_coord.x = padding_left;
                break;
        }
        draw_obj_set_transform_coord(transform_coord.sub_obj_id, transform_coord.x, transform_coord.y);
    }
    stack_destroy(&subobj_stack);
    draw_obj_clear_dirty(scene_id);
}