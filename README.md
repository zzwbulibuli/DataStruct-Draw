![image-20260409145813586](./assets/image-20260409145813586.png)



## DataStruct Draw

- 自定义了一种DSL，用于描述数组、链表、树等数据结构。

  - 使用一对花括号表示一组，组内可描述多个数据结构。单个组也需要使用花括号。

  - 语句：

    固定格式为`KEYWORD( xxx );`

    1. `array(data_struct_id, node_number, node_value_list);`：创建一个数组
    2. `list(data_struct_id, node_number, node_value_list);`：创建一个链表
    3. `node(data_struct_id, node_value);`：创建单个节点（用于创建树的根节点）
    4. `childnode(data_struct_id, tree_node_coord, node_value_list);`：根据坐标对应的节点，为其创建孩子节点
    5. `deletenode(data_struct_id, tree_node_coord, node_value_list);`：（仅）删除坐标对应的节点，节点的所有子孙节点上移一层

    括号内的参数说明：

    - `data_struct_id`：自定义整数类型ID，用于标识一个数据结构对象。同一组内不同数据结构不能相同，不同组是独立ID空间

    - `node_number`：序列类型（数组、链表）的节点的个数

    - `node_value_list`：节点的值列表。每个值通过空格来间隔，从第一个节点起，从左到右表示每个节点的值。每个值可以是整数、单个字符（需要用单引号括起来）、字符串（需要用双引号括起来）。使用`''`或`""`可以表示节点无值。

      值列表的值个数应当小于等于节点个数。

    - `node_value`：单个节点的值。

    - `tree_node_coord`：树节点的坐标，格式为`(level, level_number)`。level为节点所在的层数（根节点为第0层，从根节点往下递增层数），level_number为节点所在层中，从左向右的顺序计数（层中最左节点的计数为0）。

- 使用DSL描述所需绘制的数据结构，生成一份SVG文件，可在浏览器中打开。



## 示例

### 创建一个数组或链表

~~~c
{
    array(1, 10, '' '' '' '' '' 1 2 3 4 5);
}
~~~

SVG文件打开效果（红色为组的边框）：

<img src="./assets/image-20260409140652536.png" alt="image-20260409140652536" style="zoom:50%;" />

~~~c
{
    array(1, 10, '' '' '' '' '' 1 2 3 4 5);
    list(3, 10, 'a' 'b' 'c' '' '' '' 1 2 3);
}
~~~

SVG文件打开效果（list的节点值列表中，没有对最后一个节点设置值）：

<img src="./assets/image-20260409140920347.png" alt="image-20260409140920347" style="zoom:50%;" />

### 创建树

~~~c
{
    node(1, "root");
}
~~~

SVG文件打开效果：

<img src="./assets/image-20260409141141561.png" alt="image-20260409141141561" style="zoom:50%;" />

~~~c
{
    node(1, "root");
    childnode(1, (0,0), 'a' 'b' 'c');
}
~~~

SVG文件打开效果：

<img src="./assets/image-20260409141251904.png" alt="image-20260409141251904" style="zoom:50%;" />

~~~c
{
    node(1, "root");
    childnode(1, (0,0), 'a' 'b' 'c');
    childnode(1, (1,2), 4 5 6);
    childnode(1, (1,0), 1 2);
    childnode(1, (2,3), 51 52);			//添加孩子无顺序要求，但坐标必须是当前已描述的树结构中的合法坐标
    childnode(1, (1,1), 3);
}
~~~

SVG文件打开效果：

<img src="./assets/image-20260409141854282.png" alt="image-20260409141854282" style="zoom:50%;" />

~~~c
{
    node(1, "root");
    childnode(1, (0,0), 'a' 'b' 'c');
    childnode(1, (1,2), 4 5 6);
    childnode(1, (1,0), 1 2);
    childnode(1, (2,3), 51 52);
    childnode(1, (1,1), 3);
    deletenode(1, (2,3));
}
~~~

SVG文件打开效果：

<img src="./assets/image-20260409142039037.png" alt="image-20260409142039037" style="zoom:50%;" />

## 项目结构

- `front_end` ：词法分析、语法分析、IR（中间表示）、转换层（IR转换为绘制对象树）
- `back_end` ：SVG代码生成
- `layout`：自动布局计算
- `drawobj`：绘图对象管理
- `common`：通用数据结构（vector、hash、pool等）





## 未来计划

- 加入终端交互和SVG实时渲染窗口
- 实现可视化交互