#include "layout_ds.h"
#include "converter.h"


//-------------------------------内部静态函数声明---------------------------
static void set_tree_bounding_box(DrawObj_Global_ID tree);
static void set_tree_Transform(DrawObj_Global_ID tree);
static void set_treenode_bounding_box(DrawObj_Global_ID shape_id);


//-------------------------------序列布局算法-------------------------------
#define LIST_ARROW_LENGTH 30

void layout_ds_seq(DrawObj_Global_ID seq_id) {
    const comp_obj* seq_const = (const comp_obj*)draw_obj_get_const(seq_id);
    if (!seq_const) {
        printf("ERROR: func: layout_ds_seq(). seq obj is NULL.\n");
        return;
    }
    if (seq_const->basedata.drawobj_type != DRAW_OBJ_TYPE_COMP) { return; }

    const seqObj_desc* seq_desc = (const seqObj_desc*)seq_const->custom_data;
    if (!seq_desc) {
        printf("ERROR: func: layout_ds_seq(). seq custom data is NULL.\n");
        return;
    }
    Vector* ordered_nodes = &seq_desc->ordered_nodeseq;
    int node_count = vector_get_size(ordered_nodes);
    if (node_count == 0) { return; }

    //设置节点间的距离。数组为0，链表为箭头长度
    const float node_gap = (seq_desc->seq_type == LIST) ? LIST_ARROW_LENGTH : 0.0f;

    //初始化布局相关变量
    Transform node_transform = { {0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 0.0f, 0.0f} };
    float current_x = 0.0f;         //水平排布起始坐标
    float max_height = 0.0f;        //序列总高度 = 最高节点的高度

    //遍历有序节点ID列表，为每个节点设置包围盒和centre/Rect的左上角
    for (int i = 0; i < node_count; i++) {
        DrawObj_Global_ID* node_id_ptr = (DrawObj_Global_ID*)vector_get_elem(ordered_nodes, i);
        if (!node_id_ptr) {
            printf("ERROR: func: layout_ds_seq(). node vector elem NULL, index:%d.\n", i);
            continue;
        }
        DrawObj_Global_ID node_id = *node_id_ptr;
        const simple_shape_obj* node = draw_obj_get_const(node_id);
        if (!node) {
            printf("ERROR: func: layout_ds_seq(). node obj NULL, id:%llu.\n", node_id);
            continue;
        }

        //更新节点的transform
        node_transform.x = current_x;       //y已经初始化为0
        draw_obj_set_transform(node_id, node_transform);

        //设置节点的包围盒，并设置centre/Rect的左上角。节点的包围盒不由文字的包围盒决定
        Bounding_Box node_bbox = { 0 };
        if (node->type == SHA_TYPE_RECT) {
            const simple_shape_rect* rect = (const simple_shape_rect*)node;
            node_bbox.width = rect->rect_shape.width;
            node_bbox.height = rect->rect_shape.height;

            Rect newrect = (Rect){ 0.0f, 0.0f, rect->rect_shape.width, rect->rect_shape.height };
            simple_shape_set_rect(node_id, newrect);
        }
        else if (node->type == SHA_TYPE_CIRCLE) {
            const simple_shape_circle* circle = (const simple_shape_circle*)node;
            node_bbox.width = circle->radius * 2;
            node_bbox.height = node_bbox.width;

            Point centre = (Point){ circle->radius, circle->radius };
            simple_shape_set_circle_centre(node_id, centre);
        }
        draw_obj_set_bounding_box(node_id, node_bbox);          //设置包围盒

        //获取文字对象（目前，文字对象是形状的唯一挂载子对象）
        DrawObj_Global_ID text_id = INVALID_DRAW_ID;
        int child_cnt = vector_get_size(&node->basedata.children);
        for (int j = 0; j < child_cnt; j++) {
            DrawObj_Global_ID* child_id_ptr = (DrawObj_Global_ID*)vector_get_elem(&node->basedata.children, j);
            if (!child_id_ptr) {
                printf("ERROR: func: layout_ds_seq(). text child elem NULL, index:%d.\n", j);
                continue;
            }
            DrawObj_Global_ID child_id = *child_id_ptr;
            const DrawObj* child_obj = (const DrawObj*)draw_obj_get_const(child_id);
            if (child_obj && child_obj->drawobj_type == DRAW_OBJ_TYPE_TEXT) {
                text_id = child_id;
                break;
            }
        }

        //设置文字对象的包围盒
        Bounding_Box text_bbox = set_text_obj_bounding_box(text_id, node_bbox.width, node_bbox.height);

        //设置节点的文字对象的transform，上下左右居中
        Transform text_transform = { 0 };
        text_transform.x = (node_bbox.width - text_bbox.width) / 2.0f;
        text_transform.y = (node_bbox.height - text_bbox.height) / 2.0f;
        draw_obj_set_transform(text_id, text_transform);

        //更新总宽度、最大高度
        current_x += node_bbox.width;
        current_x += node_gap;
        max_height = node_bbox.height > max_height ? node_bbox.height : max_height;
    }

    //如果是链表，则为每个箭头设置坐标。过程中累加seq_width
    if (seq_desc->seq_type == LIST) {
        const DrawObj* seq_base = &seq_const->basedata;
        int child_cnt = vector_get_size(&seq_base->children);

        for (int i = 0; i < child_cnt; i++) {
            DrawObj_Global_ID* child_id_ptr = (DrawObj_Global_ID*)vector_get_elem(&seq_base->children, i);
            if (!child_id_ptr) {
                printf("ERROR: func: layout_ds_seq(). arrow child elem NULL, index:%d.\n", i);
                continue;
            }
            DrawObj_Global_ID child_id = *child_id_ptr;
            const DrawObj* child = draw_obj_get_const(child_id);
            if (!child) {
                printf("ERROR: func: layout_ds_seq(). arrow obj NULL, id:%llu.\n", child_id);
                continue;
            }

            //只处理箭头对象
            if (child->drawobj_type == DRAW_OBJ_TYPE_SIMPLE_SHAPE &&
                simple_shape_get_type(child_id) == SHA_TYPE_ARROW) {
                const simple_shape_line* arrow = (const simple_shape_line*)child;
                DrawObj_Global_ID nodeA_id = arrow->connect_A;
                DrawObj_Global_ID nodeB_id = arrow->connect_B;

                const DrawObj* nodeA = draw_obj_get_const(nodeA_id);
                const DrawObj* nodeB = draw_obj_get_const(nodeB_id);
                if (!nodeA || !nodeB) {
                    printf("ERROR: func: layout_ds_seq(). arrow connect node NULL.\n");
                    continue;
                }

                //计算箭头起点（A右侧中心点）
                Point start = {
                    nodeA->transform.x + nodeA->area.width,
                    nodeA->transform.y + nodeA->area.height / 2.0f
                };
                //计算箭头终点（B左侧中心点）
                Point end = {
                    nodeB->transform.x,
                    nodeB->transform.y + nodeB->area.height / 2.0f
                };

                simple_shape_set_arrow_points(child_id, start, end);
            }
        }
    }

    //设置序列容器的包围盒
    current_x -= node_gap;          //减去循环里多加的一次gap
    Bounding_Box seq_bbox = {
        .width = current_x,
        .height = max_height
    };
    draw_obj_set_bounding_box(seq_id, seq_bbox);
}


//-------------------------------树布局算法---------------------------------

#define LAYER_GAP_VERTICAL 50.0f       //层之间的间隙
#define TREE_GAP_HORIZON 20.0f         //树之间的间隙。单独的两个叶子之间的间隙也是这个，因为叶子也是一棵树

//目前为了简洁，固定节点之间的间距（基于默认的节点大小）。以后会升级为根据节点大小来动态调整间距
//文字的area宽度，不应该超过节点的area的宽度的两倍
void layout_ds_tree(DrawObj_Global_ID tree) {
    set_tree_bounding_box(tree);
    set_tree_Transform(tree);
}

//设置树的包围盒（后序遍历）
static void set_tree_bounding_box(DrawObj_Global_ID tree) {
    const comp_obj* tree_const = (const comp_obj*)draw_obj_get_const(tree);
    if (!tree_const) {
        printf("ERROR: func: set_tree_bounding_box(). tree obj is NULL.\n");
        return;
    }

    //获取树的根节点对象，并设置根节点的区域大小
    const treeObj_desc* desc = (const treeObj_desc*)tree_const->custom_data;
    if (!desc) {
        printf("ERROR: func: set_tree_bounding_box(). tree custom data is NULL.\n");
        return;
    }
    DrawObj_Global_ID root = desc->root;
    set_treenode_bounding_box(root);                           //设置单个节点的包围盒大小（节点自身宽高）

    //用局部变量来累积树的宽高
    const DrawObj* root_const = draw_obj_get_const(root);   //获取根节点对象的指针
    if (!root_const) {
        printf("ERROR: func: set_tree_bounding_box(). root obj NULL, id:%llu.\n", root);
        return;
    }

    float sum_width = 0.0f;                             //所有子树的总宽度（包括子树水平间间距）
    float max_subtree_height = 0.0f;                    //所有子树的最大高度
    float root_width = root_const->area.width;          //缓存根节点的宽度到栈
    float root_height = root_const->area.height;        //缓存根节点的高度到栈

    //递归设置每个子树的布局
    int child_obj_cnt = vector_get_size(&tree_const->basedata.children);
    for (int i = 0; i < child_obj_cnt; i++) {
        DrawObj_Global_ID* cur_child_ptr = (DrawObj_Global_ID*)vector_get_elem(&tree_const->basedata.children, i);
        if (!cur_child_ptr) {
            printf("ERROR: func: set_tree_bounding_box(). child vector elem NULL, index:%d.\n", i);
            continue;
        }
        DrawObj_Global_ID cur_child_obj = *cur_child_ptr;   //获取当前子对象

        //跳过根节点
        if (cur_child_obj != root) {
            const DrawObj* drawobj = draw_obj_get_const(cur_child_obj);     //获取当前子对象的元数据指针
            if (!drawobj) {
                printf("ERROR: func: set_tree_bounding_box(). child obj NULL, id:%llu.\n", cur_child_obj);
                continue;
            }

            //仅处理组合对象（子树），其它对象（line对象）跳过
            if (drawobj->drawobj_type == DRAW_OBJ_TYPE_COMP) {
                set_tree_bounding_box(cur_child_obj);          //递归设置子树的区域大小

                const comp_obj* subtree = (const comp_obj*)drawobj;
                sum_width += subtree->basedata.area.width;      //累加子树宽度
                sum_width += TREE_GAP_HORIZON;                  //累加水平间距

                //更新所有子树的最大高度
                float cur_subtree_height = subtree->basedata.area.height;
                max_subtree_height = (max_subtree_height > cur_subtree_height) ?
                    max_subtree_height : cur_subtree_height;
            }
        }
    }

    //设置树对象的包围盒
    Bounding_Box area = { 0 };

    //注意，如果有孩子，才需要修正和累加子树高度、层间间距
    if (sum_width > 0.0f) {
        sum_width -= TREE_GAP_HORIZON;              //修正循环多累加的一次水平间距
        max_subtree_height += LAYER_GAP_VERTICAL;   //累加上层间间距
        max_subtree_height += root_height;          //累加上根节点高度
        area.height = max_subtree_height;
        area.width = sum_width;
    }
    else {
        area.width = root_width;
        area.height = root_height;
    }
    draw_obj_set_bounding_box(tree, area);          //设置子树的包围盒
}

//设置树的相对父对象的变换（层序遍历），这里暂时只设置相对坐标，其它变换属性为默认值
//后续需要修改关于对象的类型不匹配的处理
//注意，本函数并没有设置tree本身的transform中的相对坐标。tree的这个应当在其父对象的布局中设置
static void set_tree_Transform(DrawObj_Global_ID tree_id) {
    //初始化队列(层序遍历)
    Queue tree_queue;
    queue_init(&tree_queue, sizeof(DrawObj_Global_ID));
    queue_enqueue(&tree_queue, &tree_id);      //根树入队

    //层序遍历主循环
    while (!queue_is_empty(&tree_queue)) {
        DrawObj_Global_ID cur_tree_id;
        queue_dequeue(&tree_queue, &cur_tree_id);   //出队一个对象

        //获取树对象的自定义描述信息
        const comp_obj* cur_tree = (const comp_obj*)draw_obj_get_const(cur_tree_id);
        if (!cur_tree) {
            printf("ERROR: func: set_tree_Transform(). cur tree NULL, id:%llu.\n", cur_tree_id);
            continue;
        }
        if (cur_tree->basedata.drawobj_type != DRAW_OBJ_TYPE_COMP) { continue; }
        const treeObj_desc* tree_desc = (const treeObj_desc*)cur_tree->custom_data;
        if (!tree_desc) {
            printf("ERROR: func: set_tree_Transform(). tree custom data NULL.\n");
            continue;
        }                                           //如果自定义描述信息不存在，则实际上应该是错误的
        const DrawObj* tree_basedata = &cur_tree->basedata;                 //创建一个树容器的基类信息指针，便于后续访问

        //获取根节点的ID，以及有序子树列表
        DrawObj_Global_ID cur_root_id = tree_desc->root;
        Vector* ordered_subtrees = &tree_desc->ordered_subtrees;
        int subtrees_count = vector_get_size(ordered_subtrees);             //子树的个数
        const DrawObj* cur_root = (const DrawObj*)draw_obj_get_const(cur_root_id);
        if (!cur_root) {
            printf("ERROR: func: set_tree_Transform(). cur root NULL, id:%llu.\n", cur_root_id);
            continue;
        }

        Transform transform = (Transform){ {0, 0}, {1, 1}, {0, 0, 0} };     //创建一个transform局部变量，并初始化

        //设置根节点的transform（根节点位于树容器的顶部，水平居中）
        transform.x = (tree_basedata->area.width - cur_root->area.width) / 2.0f;
        transform.y = 0.0f;
        draw_obj_set_transform(cur_root_id, transform);

        //变量在缓存/寄存器上，所以顺便地计算根节点的连接点，后面使用
        Point root_connect_point = (Point){
            transform.x + cur_root->area.width / 2.0f,
            transform.y + cur_root->area.height
        };

        //获取文字对象（目前，文字对象是形状的唯一挂载子对象）
        DrawObj_Global_ID text_id = INVALID_DRAW_ID;
        int child_cnt = vector_get_size(&cur_root->children);
        for (int i = 0; i < child_cnt; i++) {
            DrawObj_Global_ID* child_id_ptr = (DrawObj_Global_ID*)vector_get_elem(&cur_root->children, i);
            if (!child_id_ptr) {
                printf("ERROR: func: set_tree_Transform(). text child elem NULL, index:%d.\n", i);
                continue;
            }
            DrawObj_Global_ID child_id = *child_id_ptr;
            const DrawObj* child_obj = (const DrawObj*)draw_obj_get_const(child_id);
            if (child_obj && child_obj->drawobj_type == DRAW_OBJ_TYPE_TEXT) {
                text_id = child_id;
                break;
            }
        }

        //设置根节点的文字对象的transform，上下左右居中
        const DrawObj* text = (const DrawObj*)draw_obj_get_const(text_id);
        if (text) {
            transform.x = (cur_root->area.width - text->area.width) / 2.0f;
            transform.y = (cur_root->area.height - text->area.height) / 2.0f;
            draw_obj_set_transform(text_id, transform);
        }

        //遍历有序子树列表，设置所有子树的transform
        transform.x = 0.0f;                                                 //子树的左边界的x相对坐标。初始化为0，因为最左子树在树容器的最左边
        transform.y = cur_root->area.height + LAYER_GAP_VERTICAL;           //子树的上边界的y相对坐标。所有子树都是相同的
        for (int i = 0; i < subtrees_count; i++) {
            DrawObj_Global_ID* cur_subtree_ptr = (DrawObj_Global_ID*)vector_get_elem(ordered_subtrees, i);
            if (!cur_subtree_ptr) {
                printf("ERROR: func: set_tree_Transform(). subtree elem NULL, index:%d.\n", i);
                continue;
            }
            DrawObj_Global_ID cur_subtree_id = *cur_subtree_ptr;
            const DrawObj* cur_subtree = (const DrawObj*)draw_obj_get_const(cur_subtree_id);
            if (!cur_subtree) {
                printf("ERROR: func: set_tree_Transform(). subtree obj NULL, id:%llu.\n", cur_subtree_id);
                continue;
            }

            draw_obj_set_transform(cur_subtree_id, transform);
            queue_enqueue(&tree_queue, &cur_subtree_id);                    //将子树容器加入队列
            transform.x += cur_subtree->area.width;
            transform.x += TREE_GAP_HORIZON;
        }

        //设置所有连线的坐标
        int child_obj_cnt = vector_get_size(&tree_basedata->children);      //子对象的个数
        for (int i = 0; i < child_obj_cnt; i++) {
            DrawObj_Global_ID* cur_sub_ptr = (DrawObj_Global_ID*)vector_get_elem(&tree_basedata->children, i);
            if (!cur_sub_ptr) {
                printf("ERROR: func: set_tree_Transform(). line child elem NULL, index:%d.\n", i);
                continue;
            }
            DrawObj_Global_ID cur_sub_obj_id = *cur_sub_ptr;
            const DrawObj* cur_sub_obj = (const DrawObj*)draw_obj_get_const(cur_sub_obj_id);
            if (!cur_sub_obj) {
                printf("ERROR: func: set_tree_Transform(). line obj NULL, id:%llu.\n", cur_sub_obj_id);
                continue;
            }

            if (cur_sub_obj->drawobj_type == DRAW_OBJ_TYPE_SIMPLE_SHAPE &&
                simple_shape_get_type(cur_sub_obj_id) == SHA_TYPE_LINE) {
                const simple_shape_line* line = (const simple_shape_line*)cur_sub_obj;

                //设置连线连接的另一个非根节点对象
                DrawObj_Global_ID not_root_node_id = line->connect_B;
                if (not_root_node_id == cur_root_id) {
                    not_root_node_id = line->connect_A;
                }

                const DrawObj* not_root_node = (const DrawObj*)draw_obj_get_const(not_root_node_id);
                if (!not_root_node) {
                    printf("ERROR: func: set_tree_Transform(). line connect node NULL.\n");
                    continue;
                }
                //计算另一个非根节点对象的连接点坐标（相对树容器的坐标）
                Point not_root_connect_point;
                not_root_connect_point.x = not_root_node->transform.x + not_root_node->area.width / 2.0f;
                not_root_connect_point.y = not_root_node->transform.y;

                simple_shape_set_line_points(cur_sub_obj_id, root_connect_point, not_root_connect_point);
            }
        }
    }
    queue_destroy(&tree_queue);
}

//设置树节点的包围盒
static void set_treenode_bounding_box(DrawObj_Global_ID shape_id) {
    const simple_shape_obj* shape = (const simple_shape_obj*)draw_obj_get_const(shape_id);
    if (!shape) {
        printf("ERROR: func: set_treenode_bounding_box(). shape obj NULL, id:%llu.\n", shape_id);
        return;
    }

    //设置形状对象的矩形大小。圆形形状为外切矩形
    float shape_width, shape_height;
    if (shape->type == SHA_TYPE_RECT) {
        const simple_shape_rect* rect = (const simple_shape_rect*)shape;
        shape_width = rect->rect_shape.width;
        shape_height = rect->rect_shape.height;
    }
    else if (shape->type == SHA_TYPE_CIRCLE) {
        const simple_shape_circle* circle = (const simple_shape_circle*)shape;
        shape_width = circle->radius * 2;
        shape_height = circle->radius * 2;
    }
    else return;

    //获取文字对象（目前，文字对象是形状的唯一挂载子对象）
    DrawObj_Global_ID text_id = INVALID_DRAW_ID;
    const DrawObj* shape_basedata = &shape->basedata;
    int child_cnt = vector_get_size(&shape_basedata->children);
    for (int i = 0; i < child_cnt; i++) {
        DrawObj_Global_ID* child_id_ptr = (DrawObj_Global_ID*)vector_get_elem(&shape_basedata->children, i);
        if (!child_id_ptr) {
            printf("ERROR: func: set_treenode_bounding_box(). text child elem NULL, index:%d.\n", i);
            continue;
        }
        DrawObj_Global_ID child_id = *child_id_ptr;
        const DrawObj* child_obj = (const DrawObj*)draw_obj_get_const(child_id);
        if (child_obj && child_obj->drawobj_type == DRAW_OBJ_TYPE_TEXT) {
            text_id = child_id;
            break;
        }
    }

    //计算文字对象的包围盒，文字宽度最宽为两倍的形状宽度
    Bounding_Box text_bbox = set_text_obj_bounding_box(text_id, 2 * shape_width, shape_height);

    //设置形状对象的包围盒。
    /*  节点对象的包围盒包含文字的包围盒
    Bounding_Box shape_bbox;
    shape_bbox.width = text_bbox.width > shape_width ? text_bbox.width : shape_width;
    shape_bbox.height = shape_height;
    draw_obj_set_bounding_box(shape_id, shape_bbox);
    */
    Bounding_Box shape_bbox;
    shape_bbox.width = shape_width;     //不包含文字的包围盒
    shape_bbox.height = shape_height;
    draw_obj_set_bounding_box(shape_id, shape_bbox);

    if (shape->type == SHA_TYPE_CIRCLE) {                   //如果是圆形，设置centre为包围盒的中心
        Point centre = (Point){ shape_bbox.width / 2.0f ,shape_bbox.height / 2.0f };
        simple_shape_set_circle_centre(shape_id, centre);
    }
    else if (shape->type == SHA_TYPE_RECT) {                //如果是矩形，设置rect的左上角的相对坐标
        Rect newrect;
        newrect.x = (shape_bbox.width - shape_width) / 2.0f;
        newrect.y = 0.0f;
        newrect.width = shape_width;
        newrect.height = shape_height;
        simple_shape_set_rect(shape_id, newrect);
    }
}