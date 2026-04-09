#ifndef LAYOUT_DS_H
#define LAYOUT_DS_H

#include "layout_internal.h"

/**
 * @brief 序列(数组/链表)布局算法入口
 * @param seq_id 序列组合对象ID
 * @note 该函数并不设置seq_id对象的transform坐标
 */
void layout_ds_seq(DrawObj_Global_ID seq_id);

/**
 * @brief 树形布局算法入口
 * @param tree 树组合对象ID
 * @note 该函数并不设置tree_id对象的transform坐标
 */
void layout_ds_tree(DrawObj_Global_ID tree);


#endif  /*  LAYOUT_DS_H */