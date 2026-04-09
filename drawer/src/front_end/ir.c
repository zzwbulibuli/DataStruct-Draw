#include "ir.h"
#include "vector.h"
#include "mem_utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

static Vector groups;			//用动态数组管理所有组，元素为Group类型的结构体

//----------------------------------内部函数前置声明-------------------------------------
static TreeNode* find_tree_node(int group, int treeID, int* coord);


//-------------------------外部接口函数（面向语法分析模块）--------------------------------
void init_ir(void) {
	vector_init(&groups, sizeof(Group));			//初始化组列表
}

bool ir_new_group_start(int group_idx) {					//组的开始
	Group group;					//局部变量，可以避免管理动态分配内存
	vector_init(&group.objs, sizeof(ir_DS_Obj));

	if (group_idx != vector_get_size(&groups)) { return false; }
	vector_push(&groups, &group);

	return true;
}

bool ir_new_group_end(int group) {						//组结束，目前不需要任何执行逻辑
	return true;
}

void ir_create_seq(int group, int ID, enum SequenceType seq_type, enum NodeShapeType node_type, int size, char** nodevals, int nodevals_size) {
	Group* G = (Group*)vector_get_elem(&groups, group);	//获取组
	if (!G) {
		fprintf(stderr, "ERROR: Group %d not exist\n", group);
		exit(EXIT_FAILURE);
	}

	//深拷贝
	char** deep_nodevals = NULL;
	if (nodevals_size > 0 && nodevals != NULL) {
		deep_nodevals = malloc(nodevals_size * sizeof(char*));
		CHECK_ALLOC(deep_nodevals);
		for (int i = 0; i < nodevals_size; i++) {
			deep_nodevals[i] = malloc(strlen(nodevals[i]) + 1);
			CHECK_ALLOC(deep_nodevals[i]);
			strcpy(deep_nodevals[i], nodevals[i]);		//深拷贝，不共享指针
		}
	}

	SequenceObj list = {
		seq_type,
		node_type,
		size,
		ID,
		deep_nodevals,
		nodevals_size
	};
	ir_DS_Obj dsObj = {					//绘制对象
		IR_OBJ_SEQUENCE,
		list
	};
	vector_push(&G->objs, &dsObj);		//将数组对象加入到组的对象列表中
}

//创建根节点
void ir_create_root(int group, int treeID, enum NodeShapeType node_type, char* nodeval) {
	Group* G = (Group*)vector_get_elem(&groups, group);
	if (!G) {
		fprintf(stderr, "ERROR: Group %d not exist\n", group);
		exit(EXIT_FAILURE);
	}

	TreeNode* root = (TreeNode*)calloc(1, sizeof(TreeNode));	//calloc初始化
	CHECK_ALLOC(root);

	//构成双向循环链表，简化判空逻辑
	root->pre_in_level = root;
	root->next_in_level = root;

	if (nodeval != NULL) {
		root->nodeval = malloc(strlen(nodeval) + 1);
		CHECK_ALLOC(root->nodeval);
		strcpy(root->nodeval, nodeval);				//深拷贝，不直接赋值指针
	}
	else { root->nodeval = NULL; }

	TreeObj tree = {
		node_type,
		root,
		treeID
	};
	ir_DS_Obj dsObj = {
		IR_OBJ_TREE,
		{.tree_obj = tree}					//指定联合成员来初始化
	};
	vector_push(&G->objs, &dsObj);		//将树对象加入到组的对象列表中
}

void ir_create_childnode(int group, int treeID, int* coord, char** nodevals, int nodevals_size) {
	if (nodevals_size == 0 || !nodevals) return;
	TreeNode* curnode = find_tree_node(group, treeID, coord);

	//为所有孩子构建为双向循环链表
	TreeNode* new_child_head = NULL; 		//新子链表的头节点
	TreeNode* new_child_tail = NULL; 		//新子链表的尾节点

	for (int i = 0; i < nodevals_size; i++) {
		TreeNode* newchild = (TreeNode*)calloc(1, sizeof(TreeNode));
		CHECK_ALLOC(newchild);

		newchild->nodeval = malloc(strlen(nodevals[i]) + 1);	//深拷贝节点值
		CHECK_ALLOC(newchild->nodeval);
		strcpy(newchild->nodeval, nodevals[i]);
		newchild->parent = curnode;       //父节点指向目标节点

		//构建新子节点的双向循环链表
		if (!new_child_head) {
			//第一个节点：前驱、后继都指向自己（循环）
			new_child_head = newchild;
			new_child_tail = newchild;
			newchild->pre_in_level = newchild;
			newchild->next_in_level = newchild;
		}
		else {
			//后续节点：插入到尾部，维护双向循环
			newchild->pre_in_level = new_child_tail;   //新节点前驱=尾节点
			newchild->next_in_level = new_child_head;  //新节点后继=头节点（循环）
			new_child_tail->next_in_level = newchild;  //原尾节点后继=新节点
			new_child_head->pre_in_level = newchild;   //头节点前驱=新节点（循环）
			new_child_tail = newchild;                 //更新尾节点为新节点
		}
	}

	//找到pre_of_childlink，这是孩子双向循环链表的前序节点
	TreeNode* pre_of_childlink = NULL;
	if (curnode->child_count != 0) {	//curnode有孩子
		pre_of_childlink = curnode->firstchild;		//从当前节点的第一个孩子开始，向右走到最右孩子上
		int cnt = curnode->child_count;
		for (int i = 1; i < cnt; i++) {
			pre_of_childlink = pre_of_childlink->next_in_level;
		}
	}
	else {								//curnode并没有孩子
		TreeNode* curnode_leftbro = curnode->pre_in_level;
		while (curnode_leftbro != curnode && curnode_leftbro->firstchild == NULL) {
			curnode_leftbro = curnode_leftbro->pre_in_level;
		}
		if (curnode_leftbro != curnode) {
			pre_of_childlink = curnode_leftbro->firstchild;
			int cnt = curnode_leftbro->child_count;
			for (int i = 1; i < cnt; i++) {
				pre_of_childlink = pre_of_childlink->next_in_level;
			}
		}
	}

	if (pre_of_childlink) {		//如果不为真，说明下一层没有任何节点，孩子链表直接插入即可
		//将孩子循环链表插入到pre_of_childlink后
		TreeNode* old_next = pre_of_childlink->next_in_level;
		//双向链接
		pre_of_childlink->next_in_level = new_child_head;
		new_child_head->pre_in_level = pre_of_childlink;
		new_child_tail->next_in_level = old_next;
		old_next->pre_in_level = new_child_tail;
	}
	if (curnode->child_count == 0) {	//父节点原本无孩子，设置第一个孩子
		curnode->firstchild = new_child_head;
	}
	// 更新孩子数量
	curnode->child_count += nodevals_size;
}

//删除一个节点，其所有孩子挂到节点的父亲下（子孙整体上移一层）
void ir_delete_node(int group, int treeID, int* coord) {
	TreeNode* deletenode = find_tree_node(group, treeID, coord);
	if (deletenode == NULL) {
		exit(EXIT_FAILURE);
	}

	TreeNode* firstnode = deletenode->firstchild;	//deletenode为根节点的子树的某层中，最左的节点。初始化为需删除节点的第一个孩子
	TreeNode* lastnode = firstnode;					//deletenode为根节点的子树的某层中，最右的节点
	TreeNode* upperlevel_firstnode_pre = deletenode->pre_in_level;	//deletenode为根节点的子树中，firstnode的上一层中的firstnode的pre
	TreeNode* upperlevel_lastnode_next = deletenode->next_in_level;	//deletenode为根节点的子树中，firstnode的上一层中的lastnode的next

	//初始化lastnode，并更新deletenode的所有孩子的parent
	int cnt = deletenode->child_count;
	for (int i = 0; i < cnt - 1; i++) {				//注意，cnt减去1。因为否则会多走一次
		lastnode->parent = deletenode->parent;
		lastnode = lastnode->next_in_level;
	}
	lastnode->parent = deletenode->parent;			//最后一个节点还没有设置parent

	if (deletenode->next_in_level != deletenode) {	//如果deletenode层只有deletenode一个节点，则不执行循环
		//循环将deletenode子树的每一层上移一层，直到没有子节点
		while (firstnode) {
			//将当前子层拼接到上层循环链表中
			upperlevel_firstnode_pre->next_in_level = firstnode;
			upperlevel_lastnode_next->pre_in_level = lastnode;

			//临时存储
			TreeNode* temp_firstnode = firstnode;		//保存当前子层拼接前的首节点（用于后续break判断和找下一层的边界）
			TreeNode* temp_lastnode = lastnode;			//保存当前子层拼接前的尾节点
			TreeNode* temp_upperlevel_pre = firstnode->pre_in_level;	//保存当前子层拼接前的内部前驱（用于下一层拼接时的upperlevel指针）
			TreeNode* temp_upperlevel_next = lastnode->next_in_level;	//保存当前子层拼接前的内部后继

			//更新firstnode和lastnode的前驱和后继
			firstnode->pre_in_level = upperlevel_firstnode_pre;			//完成当前子层与上层链表的双向拼接
			lastnode->next_in_level = upperlevel_lastnode_next;

			if (temp_firstnode->pre_in_level == temp_lastnode) {	//说明当前层除了deletenode子树的这层，没有其它节点（当前子层是独立的双向循环链表）
				break;		//直接结束循环即可
			}

			//更新，准备处理下一层
			upperlevel_firstnode_pre = temp_upperlevel_pre;	//将upperlevel指针更新为当前子层拼接前的内部边界，用于下一层的拼接
			upperlevel_lastnode_next = temp_upperlevel_next;

			if (firstnode == lastnode) {	//当前层只有一个节点，直接取它的孩子
				firstnode = firstnode->firstchild;
			}
			else {		//遍历当前层，找第一个有孩子的节点
				while (firstnode != lastnode && firstnode->firstchild == NULL) {
					firstnode = firstnode->next_in_level;
				}
				if (firstnode->firstchild == NULL) {	//如果遍历完当前层所有节点都没有孩子，直接设为NULL结束循环
					firstnode = NULL;
				}
				else {		//找到了有孩子的节点，取它的第一个孩子作为下一子层的首节点
					firstnode = firstnode->firstchild;
				}
			}

			//找到下一层的最右节点
			if (firstnode != NULL) { 		//只有firstnode有效时才找lastnode，避免空指针
				//从当前层的lastnode往左遍历，找最后一个有孩子的节点
				while (lastnode != temp_firstnode && lastnode->firstchild == NULL) {
					lastnode = lastnode->pre_in_level;
				}
				if (lastnode->firstchild != NULL) {
					//找到了有孩子的节点，取它的最后一个孩子作为下一层尾
					int child_cnt = lastnode->child_count;
					lastnode = lastnode->firstchild;
					for (int i = 0; i < child_cnt - 1; i++) {
						lastnode = lastnode->next_in_level;
					}
				}
				else {		//当前层所有节点都没有孩子，lastnode设为NULL（和firstnode保持一致）
					lastnode = NULL;
				}
			}
		}
	}

	//如果deletenode没有孩子，那么deletenode还没有从其所在层中断开
	if (deletenode->child_count == 0) {		//deletenode所在层中可能只有deletenode一个孩子，这没关系
		deletenode->pre_in_level->next_in_level = deletenode->next_in_level;
		deletenode->next_in_level->pre_in_level = deletenode->pre_in_level;
	}

	//更新deletenode的parent的firstchild和child_count
	TreeNode* parent = deletenode->parent;
	parent->child_count = parent->child_count - 1 + deletenode->child_count;
	if (parent->firstchild == deletenode) {
		//孩子就用子树首节点，没孩子就用同层下一个节点
		parent->firstchild = deletenode->firstchild ? deletenode->firstchild : deletenode->next_in_level;
	}

	//释放deletenode
	free(deletenode->nodeval);
	free(deletenode);
}

void ir_delete_tree(int group, int treeID, int* coord) {
	TreeNode* deletenode = find_tree_node(group, treeID, coord);
	if (deletenode == NULL) {
		exit(EXIT_FAILURE);
	}

	TreeNode* firstnode = deletenode;	//deletenode为根节点的子树的某层中，最左的节点。初始化为需删除节点的第一个孩子
	TreeNode* lastnode = deletenode;	//deletenode为根节点的子树的某层中，最右的节点
}

int ir_get_groups_size(void) {
	return groups.size;
}
Vector ir_get_groups(void) {
	return groups;
}
int ir_get_objs_size(void) {
	return vector_get_size(&groups.data);
}

void ir_free_sequence(ir_DS_Obj* seq) {  	//释放array/list
	SequenceObj* obj = &seq->obj.seq_obj;
	for (int i = 0; i < obj->nodevals_size; i++) { free(obj->nodevals[i]); }
	free(obj->nodevals);

	obj->nodevals = NULL;
	obj->nodevals_size = 0;
}

void ir_free_tree(ir_DS_Obj* tree) {
	if (!tree || !tree->obj.tree_obj.root) return;

	TreeNode* first_node_in_level = tree->obj.tree_obj.root;		//层的最左节点
	while (first_node_in_level) {
		TreeNode* curnode = first_node_in_level;
		bool have_found_first = false;	//已经找到了下一层的最左节点？
		first_node_in_level = NULL;		//设为NULL，表示还没有找到下一层的最左节点
		while (curnode) {
			if (curnode->firstchild && have_found_first == false) {
				first_node_in_level = curnode->firstchild;
				have_found_first = true;
			}
			TreeNode* temp = curnode;
			curnode = curnode->next_in_level;
			free(temp->nodeval);
			free(temp);
		}
	}
	tree->obj.tree_obj.root = NULL;		//置空
}


//---------------------------------内部辅助函数---------------------------------
static TreeNode* find_tree_node(int group, int treeID, int* coord) {
	if (!coord || coord[0] < 0 || coord[1] < 0) {		//坐标检查
		fprintf(stderr, "ERROR: [ir.c] Coordinate error\n");
		return NULL;
	}

	//获取组
	Group* G = (Group*)vector_get_elem(&groups, group);
	if (!G) {
		fprintf(stderr, "ERROR: Group %d not exist\n", group);
		return NULL;
	}

	//找到组内的树对象
	ir_DS_Obj* dsObj = NULL;
	bool have_found = false;
	int G_objs_size = vector_get_size(&G->objs);	//组内的对象个数
	for (int i = 0; i < G_objs_size; i++) {			//找到组内的该树对象
		dsObj = vector_get_elem(&G->objs, i);
		if (dsObj && dsObj->type == IR_OBJ_TREE && dsObj->obj.tree_obj.id == treeID) {
			have_found = true;
			break;
		}
	}
	if (have_found == false) {
		fprintf(stderr, "ERROR: Tree ID %d not found in block %d.\n", treeID, group + 1);
		return NULL;
	}

	//获取根节点
	TreeNode* curnode = dsObj->obj.tree_obj.root;
	if (!curnode) {
		fprintf(stderr, "ERROR: [ir.c] Tree root is NULL\n");
		return NULL;
	}

	//根据坐标找到对应节点
	int decrease_cnt = coord[0];		//沿着firstchild下降的次数
	for (int i = 0; i < decrease_cnt; i++) {			//沿着firstchild下降decrease_cnt次，定位到目标层
		while (curnode && !curnode->firstchild) { curnode = curnode->next_in_level; }
		if (!curnode || !curnode->firstchild) {			//当前节点是空结点，或最左孩子为空，则坐标错误
			fprintf(stderr, "ERROR: [ir.c] Unvaluable coordinate of tree ID %d in block %d.\n", treeID, group + 1);
			return NULL;
		}
		curnode = curnode->firstchild;					//下降一次
	}
	int moveright_cnt = coord[1];		//层内向右移动的次数
	for (int i = 0; i < moveright_cnt; i++) {			//层内向右移动moveright_cnt次，定位到目标节点
		if (!curnode) {									//当前节点是空结点，则坐标错误
			fprintf(stderr, "ERROR: [ir.c] Unvaluable coordinate of tree ID %d in block %d.\n", treeID, group + 1);
			return NULL;
		}
		curnode = curnode->next_in_level;				//右移一次
	}
	if (!curnode) {
		fprintf(stderr, "ERROR: [ir.c] Unvaluable coordinate of tree ID %d in block %d.\n", treeID, group + 1);
		return NULL;
	}

	return curnode;
}