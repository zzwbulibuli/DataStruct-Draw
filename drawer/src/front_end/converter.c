#include "ir.h"
#include "draw_utils.h"
#include "converter.h"
#include "composite_type.h"
#include <stdlib.h>


//-----------------------------------布局常量------------------------------------------
#define DEFAULT_NODE_WIDTH    60.0f   //节点默认宽度
#define DEFAULT_NODE_HEIGHT   40.0f   //节点默认高度
#define DEFAULT_CIRCLE_RADIUS 20.0f   //圆形节点默认半径
#define DEFAULT_FONT_SIZE     16.0f   //文字默认字号，和节点尺寸匹配


//-----------------------------------内部工具函数声明-----------------------------------
static void seq_desc_free(void* data);
static void tree_desc_free(void* data);
static void set_default_node_size(DrawObj_Global_ID node, enum ShapeType shape_type);
static DrawObj_Global_ID convert_seqObj_to_drawObj(SequenceObj* seq);
static DrawObj_Global_ID convert_ir_group_to_drawobj(Group* group);
static DrawObj_Global_ID convert_treeObj_to_drawObj(TreeObj* tree);
static DrawObj_Global_ID convert_treeObj_to_drawObj_helper(TreeNode* root, enum ShapeType nodeshapetype);


//-----------------------------------顶层入口实现-----------------------------------
//将所有ir模块内的组转换为svgCanvas对象
DrawObj_Global_ID convert_ir_groups_to_svgCanvas(void) {
    Vector groups = ir_get_groups();                        //获取组列表
    int groupsSize = ir_get_groups_size();

    //创建一个svg画布的组合类型绘制对象
    DrawObjType comp_type = composite_type_get_DrawObjType(SVGCANVAS);
    DrawObj_Global_ID svgCanvas = create_comp_obj(NULL, NULL, comp_type);
    if (svgCanvas == INVALID_DRAW_ID) {
        printf("ERROR: func: convert_ir_groups_to_svgCanvas(). create svgCanvas failed.\n");
        return INVALID_DRAW_ID;
    }

    //循环处理svg画布下的每个组
    for (int i = 0; i < groupsSize; i++) {
        DrawObj_Global_ID curgroup = INVALID_DRAW_ID;
        Group* group = (Group*)vector_get_elem(&groups, i);  //获取当前组
        if (!group) {
            printf("ERROR: func: convert_ir_groups_to_svgCanvas(). group NULL, index:%d.\n", i);
            continue;
        }
        curgroup = convert_ir_group_to_drawobj(group);
        if (curgroup == INVALID_DRAW_ID) {
            printf("ERROR: func: convert_ir_groups_to_svgCanvas(). convert group failed, index:%d.\n", i);
            continue;
        }
        draw_obj_add_child(svgCanvas, curgroup);            //将创建的组对象挂载到svgCanvas对象下
    }
    return svgCanvas;
}


//------------------------------------释放自定义数据的回调函数---------------------------
static void tree_desc_free(void* data) {
    treeObj_desc* desc = (treeObj_desc*)data;
    if (!desc) return;
    vector_destroy(&desc->ordered_subtrees);    //释放有序子树列表
    free(desc);                                 //释放描述符
}
static void seq_desc_free(void* data) {
    seqObj_desc* desc = (seqObj_desc*)data;
    if (!desc) return;
    vector_destroy(&desc->ordered_nodeseq);
    free(desc);
}


//-----------------------------------内部工具函数实现-----------------------------------
//给节点设置初始默认大小（仅尺寸，不碰坐标）
static void set_default_node_size(DrawObj_Global_ID node, enum ShapeType shape_type) {
    if (node == INVALID_DRAW_ID) {
        printf("ERROR: func: set_default_node_size(). invalid node id.\n");
        return;
    }
    if (shape_type == SHA_TYPE_RECT) {
        simple_shape_set_rect(node, (Rect) { 0, 0, DEFAULT_NODE_WIDTH, DEFAULT_NODE_HEIGHT });
    }
    else if (shape_type == SHA_TYPE_CIRCLE) {
        simple_shape_set_circle(node, DEFAULT_CIRCLE_RADIUS);
    }
}


//-----------------------------------分组转换实现-----------------------------------
//将组转换为绘制对象树，但并不调用布局模块。绘制对象树的位置相关数据都是0
static DrawObj_Global_ID convert_ir_group_to_drawobj(Group* group) {
    if (!group) {
        printf("ERROR: func: convert_ir_group_to_drawobj(). group is NULL.\n");
        return INVALID_DRAW_ID;
    }
    int objs_size = vector_get_size(&group->objs);
    DrawObjType comp_type = composite_type_get_DrawObjType(SVGGROUP);
    DrawObj_Global_ID group_drawobj = create_comp_obj(NULL, NULL, comp_type);   //创建组合类型绘制对象（容器）
    if (group_drawobj == INVALID_DRAW_ID) {
        printf("ERROR: func: convert_ir_group_to_drawobj(). create group failed.\n");
        return INVALID_DRAW_ID;
    }

    //循环处理组内的每个对象
    for (int i = 0; i < objs_size; i++) {
        ir_DS_Obj* dsObj = (ir_DS_Obj*)vector_get_elem(&group->objs, i); //获取组内的每个数据结构对象
        if (!dsObj) {
            printf("ERROR: func: convert_ir_group_to_drawobj(). dsObj NULL, index:%d.\n", i);
            continue;
        }

        if (dsObj->type == IR_OBJ_SEQUENCE) {           //对象是序列
            SequenceObj* seq = &dsObj->obj.seq_obj;
            DrawObj_Global_ID seq_drawobj_id = convert_seqObj_to_drawObj(seq);     //创建该序列的绘制对象
            if (seq_drawobj_id == INVALID_DRAW_ID) {
                printf("ERROR: func: convert_ir_group_to_drawobj(). convert seq failed, index:%d.\n", i);
                continue;
            }
            draw_obj_add_child(group_drawobj, seq_drawobj_id);             //挂载序列的绘制对象到组绘制对象下
        }
        else if (dsObj->type == IR_OBJ_TREE) {          //对象是树
            TreeObj* tree = &dsObj->obj.tree_obj;
            DrawObj_Global_ID tree_drawobj = convert_treeObj_to_drawObj(tree);  //创建该树的绘制对象
            if (tree_drawobj == INVALID_DRAW_ID) {
                printf("ERROR: func: convert_ir_group_to_drawobj(). convert tree failed, index:%d.\n", i);
                continue;
            }
            draw_obj_add_child(group_drawobj, tree_drawobj);            //挂载树的绘制对象到组绘制对象下
        }
    }
    return group_drawobj;
}


//-----------------------------------树对象转换实现-----------------------------------
static DrawObj_Global_ID convert_treeObj_to_drawObj(TreeObj* tree) {
    if (!tree) {
        printf("ERROR: func: convert_treeObj_to_drawObj(). tree is NULL.\n");
        return INVALID_DRAW_ID;
    }
    TreeNode* root = tree->root;
    if (!root) {
        printf("ERROR: func: convert_treeObj_to_drawObj(). tree root is NULL.\n");
        return INVALID_DRAW_ID;
    }

    //确定节点的形状类型
    enum ShapeType nodeshapetype;                   //节点的绘制形状类型
    if (tree->nodeshape_type == RECTANGLE) { nodeshapetype = SHA_TYPE_RECT; }
    else if (tree->nodeshape_type == CIRCLE) { nodeshapetype = SHA_TYPE_CIRCLE; }
    else { nodeshapetype = SHA_TYPE_CIRCLE; }       //默认圆形

    //调用辅助函数创建树组合对象
    return convert_treeObj_to_drawObj_helper(root, nodeshapetype);
}

static DrawObj_Global_ID convert_treeObj_to_drawObj_helper(TreeNode* root, enum ShapeType nodeshapetype) {
    if (!root) return INVALID_DRAW_ID;      //理论上root不会为NULL。但是还是放个这个检查

    //创建树绘制对象。有可能树就只是叶子节点。但是仍然创建组合类型，因为叶子可以插入
    DrawObjType comp_type = composite_type_get_DrawObjType(TREE);
    DrawObj_Global_ID tree_drawobj = create_comp_obj(NULL, tree_desc_free, comp_type);
    if (tree_drawobj == INVALID_DRAW_ID) {
        printf("ERROR: func: convert_treeObj_to_drawObj_helper(). create tree obj failed.\n");
        return INVALID_DRAW_ID;
    }

    //创建根节点的绘制对象，挂载为tree_drawobj对象的子对象
    DrawObj_Global_ID root_drawobj = create_simple_shape_obj(nodeshapetype);    //根节点绘制对象
    if (root_drawobj == INVALID_DRAW_ID) {
        printf("ERROR: func: convert_treeObj_to_drawObj_helper(). create root node failed.\n");
        return INVALID_DRAW_ID;
    }
    set_default_node_size(root_drawobj, nodeshapetype);
    draw_obj_add_child(tree_drawobj, root_drawobj);

    //创建根节点值这个文字对象，挂载为root_drawobj对象的子对象
    if (root->nodeval != NULL) {
        DrawObj_Global_ID root_text = create_text_obj(root->nodeval);
        if (root_text == INVALID_DRAW_ID) {
            printf("ERROR: func: convert_treeObj_to_drawObj_helper(). create root text failed.\n");
        }
        else {
            text_obj_set_align(root_text, ALIGN_CENTER);
            text_obj_set_font_size(root_text, DEFAULT_FONT_SIZE);
            draw_obj_add_child(root_drawobj, root_text);
        }
    }

    //创建辅助数据
    int child_cnt = root->child_count;          //孩子的个数
    TreeNode* curchild = root->firstchild;      //当前孩子的指针
    Vector ordered_subtrees;                    //记录子树顺序的ID列表
    vector_init(&ordered_subtrees, sizeof(DrawObj_Global_ID));

    //递归处理所有孩子节点
    for (int i = 0; i < child_cnt; i++) {
        if (!curchild) {
            printf("ERROR: func: [converter.c] convert_treeObj_to_drawObj_helper(). child node NULL, index:%d.\n", i);
            break;
        }
        //递归创建子树组合对象，挂载为tree_drawobj对象的子对象。curchild不可能为空
        DrawObj_Global_ID subtree_drawobj = convert_treeObj_to_drawObj_helper(curchild, nodeshapetype);
        if (subtree_drawobj == INVALID_DRAW_ID) {
            printf("ERROR: func: convert_treeObj_to_drawObj_helper(). create subtree failed, index:%d.\n", i);
            curchild = curchild->next_in_level;
            continue;
        }
        draw_obj_add_child(tree_drawobj, subtree_drawobj);

        vector_push(&ordered_subtrees, &subtree_drawobj);       //将当前子树压入列表

        //创建根节点到当前孩子的直线对象，挂载为tree_drawobj对象的子对象
        DrawObj_Global_ID line = create_simple_shape_obj(SHA_TYPE_LINE);
        if (line == INVALID_DRAW_ID) {
            printf("ERROR: func: convert_treeObj_to_drawObj_helper(). create line failed, index:%d.\n", i);
            curchild = curchild->next_in_level;
            continue;
        }
        draw_obj_add_child(tree_drawobj, line);
        simple_shape_set_line_connect(line, root_drawobj, subtree_drawobj);

        curchild = curchild->next_in_level;                     //同层下一个节点
    }

    //挂载树的自定义描述数据
    treeObj_desc* tree_desc_data = (treeObj_desc*)malloc(sizeof(treeObj_desc));
    CHECK_ALLOC(tree_desc_data);
    tree_desc_data->root = root_drawobj;
    tree_desc_data->ordered_subtrees = ordered_subtrees;        //如果ordered_subtrees的长度为0，则表示没有孩子
    comp_obj_set_custom_data(tree_drawobj, tree_desc_data);

    return tree_drawobj;
}

//----------------------------------- 序列对象转换实现 -----------------------------------
static DrawObj_Global_ID convert_seqObj_to_drawObj(SequenceObj* seq) {
    if (seq == NULL) {
        printf("ERROR: convert_seqObj_to_drawObj: SequenceObj is NULL\n");
        return INVALID_DRAW_ID;
    }

    //创建comp_obj类型的绘制对象
    DrawObjType comp_type = composite_type_get_DrawObjType(SEQUENCE);
    DrawObj_Global_ID seq_drawobj_id = create_comp_obj(NULL, seq_desc_free, comp_type);
    if (seq_drawobj_id == INVALID_DRAW_ID) {
        printf("ERROR: create composite obj failed\n");
        return INVALID_DRAW_ID;
    }

    //确定节点的绘制形状
    enum ShapeType nodeshapetype;
    if (seq->nodeshape_type == RECTANGLE) { nodeshapetype = SHA_TYPE_RECT; }
    else if (seq->nodeshape_type == CIRCLE) { nodeshapetype = SHA_TYPE_CIRCLE; }
    else { nodeshapetype = SHA_TYPE_RECT; }

    //创建有序节点ID列表
    Vector ordered_seq;
    vector_init(&ordered_seq, sizeof(DrawObj_Global_ID));

    //为每个节点创建单独的形状对象、每个节点的值创建单独的文字对象，挂载为组合对象的子对象
    DrawObj_Global_ID pre_node_drawobj = INVALID_DRAW_ID;
    for (int i = 0; i < seq->node_count; i++) {
        //创建节点形状
        DrawObj_Global_ID node_drawobj = create_simple_shape_obj(nodeshapetype);
        if (node_drawobj == INVALID_DRAW_ID) {
            printf("ERROR: Func: convert_seqObj_to_drawObj(). create_simple_shape_obj filed.\n");
            continue;
        }
        set_default_node_size(node_drawobj, nodeshapetype);
        draw_obj_add_child(seq_drawobj_id, node_drawobj);

        //创建节点文本
        char* nodeval = (i < seq->nodevals_size) ? seq->nodevals[i] : "";   //""是一个以空字符结尾的字符串字面量
        DrawObj_Global_ID node_text = create_text_obj(nodeval);
        if (node_text == INVALID_DRAW_ID) {
            printf("ERROR: Func: convert_seqObj_to_drawObj(). create text failed, index:%d.\n", i);
        }
        else {
            text_obj_set_align(node_text, ALIGN_CENTER);
            text_obj_set_font_size(node_text, DEFAULT_FONT_SIZE);
            draw_obj_add_child(node_drawobj, node_text);
        }

        vector_push(&ordered_seq, &node_drawobj);

        //如果是链表，还需要额外为每个箭头创建单独的形状对象
        if (seq->type == SEQ_LIST && pre_node_drawobj != INVALID_DRAW_ID) {
            DrawObj_Global_ID arrow_drawobj = create_simple_shape_obj(SHA_TYPE_ARROW);
            if (arrow_drawobj == INVALID_DRAW_ID) {
                printf("ERROR: Func: convert_seqObj_to_drawObj(). create arrow failed, index:%d.\n", i);
                pre_node_drawobj = node_drawobj;
                continue;
            }
            simple_shape_set_arrow_connect(arrow_drawobj, pre_node_drawobj, node_drawobj);
            draw_obj_add_child(seq_drawobj_id, arrow_drawobj);
        }
        pre_node_drawobj = node_drawobj;
    }

    seqObj_desc* desc = (seqObj_desc*)malloc(sizeof(seqObj_desc));
    CHECK_ALLOC(desc);

    if (seq->type == SEQ_LIST) { desc->seq_type = LIST; }
    else { desc->seq_type = ARRAY; }
    desc->ordered_nodeseq = ordered_seq;
    comp_obj_set_custom_data(seq_drawobj_id, desc);

    return seq_drawobj_id;
}