#ifndef IR_H
#define IR_H

#include <stdbool.h>
#include "vector.h"

/*
    中间表示层。语法分析模块调用该模块的函数来创建逻辑结构
*/

enum NodeShapeType {
    RECTANGLE,
    CIRCLE,
};      //枚举节点形状

enum SequenceType {
    SEQ_ARRAY,
    SEQ_LIST
};		//枚举序列结构的更多类型。可能会扩展栈、队列等结构的绘制
typedef struct {
    enum SequenceType type;				//序列的类型
    enum NodeShapeType nodeshape_type;	//节点的类型。目前是默认的，未来可能支持用户通过语言来配置节点类型
    int node_count;						//序列的节点个数
    int id;								//序列的ID
    char** nodevals;					//节点的值列表
    int nodevals_size;					//值列表的大小
} SequenceObj;		//序列对象

typedef struct TreeNode {
    char* nodeval;						//节点的值
    struct TreeNode* parent;			//指向该节点的父节点
    struct TreeNode* firstchild;		//指向该节点的第一个孩子节点。用于自上而下，定位level。从根节点沿着firstchild来到的必然是一层的最左节点
    struct TreeNode* next_in_level;		//节点所在层的右一个节点的指针
    struct TreeNode* pre_in_level;      //节点所在层的左一个节点的指针
    int child_count;					//孩子节点的个数
} TreeNode;
typedef struct {
    enum NodeShapeType nodeshape_type;  //节点的类型
    TreeNode* root;
    int id;
} TreeObj;			//树对象

enum ObjType {
    IR_OBJ_SEQUENCE,
    IR_OBJ_TREE,
};                  //枚举逻辑结构对象的类型
typedef struct {
    enum ObjType type;
    union {
        SequenceObj seq_obj;
        TreeObj tree_obj;
    } obj;
} ir_DS_Obj;        //Data Structure Object

typedef struct {
    Vector objs;    //对象列表，用动态数组表示，类型为ir_DS_Obj结构体
} Group;            //一组



void init_ir(void);
bool ir_new_group_start(int group);
bool ir_new_group_end(int group);
void ir_create_seq(int group, int ID, enum SequenceType seq_type, enum NodeShapeType node_type, int size, char** nodevals, int nodevals_size);
void ir_create_root(int group, int treeID, enum NodeShapeType node_type, char* nodeval);
void ir_create_childnode(int group, int treeID, int* coord, char** nodevals, int nodevals_size);
void ir_delete_node(int group, int treeID, int* coord);
void ir_delete_tree(int group, int treeID, int* coord);

void ir_free_sequence(ir_DS_Obj* seq);
void ir_free_tree(ir_DS_Obj* tree);

//面向converter模块
Vector ir_get_groups(void);         //获取管理所有组的组列表
int ir_get_groups_size(void);       //给出组列表的大小
int ir_get_objs_size(void);         //获取管理所有对象的对象列表的大小


#endif // !IR_H