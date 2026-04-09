#ifndef CONVERTER_H
#define CONVERTER_H

/*
    将ir层的逻辑对象转换为绘制对象树
    仅做结构转换 + 默认尺寸设置，不处理布局坐标
    树结构的对象树：
        对象包括：组合类型（子树）、形状类型（根节点）、line类型（连线）。单个节点是子树
        子树类型的子对象包括：根节点（shape类型）、子树（comp类型）、连线（line类型）
        根节点的ID在子树类型的自定义描述数据中给出，其中还包括有序子树ID列表
*/

#include "draw_obj.h"

typedef struct {
    DrawObj_Global_ID root;
    Vector ordered_subtrees;     //有序子树的ID列表（动态数组类型为DrawObj_Global_ID
} treeObj_desc;     //树这个组合类型的描述信息

enum Seq_Type {
    ARRAY, LIST
};
typedef struct {
    enum Seq_Type seq_type;
    Vector ordered_nodeseq;     //有序节点的ID列表
} seqObj_desc;

//顶层转换入口：将IR所有分组转换为SVG画布根绘制对象
DrawObj_Global_ID convert_ir_groups_to_svgCanvas(void);

#endif