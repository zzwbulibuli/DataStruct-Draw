#include "draw_obj_internal.h"


#define ID_POOLID_BIT_OFFSET  (56)                      //ID相对0位的偏置位数：56位
#define ID_HANDLE_MASK        (0x00FFFFFFFFFFFFFFULL)   //获取ID的掩码
//管理全局ID的宏函数
#define GET_HANDLE_FROM_ID(id) ((PoolHandle)((id) & ID_HANDLE_MASK))        //获取句柄
#define GET_POOLID_FROM_ID(id) ((uint8_t)((id) >> ID_POOLID_BIT_OFFSET))    //获取池ID
#define MAKE_ID(handle, poolID) (((uint64_t)(poolID) << ID_POOLID_BIT_OFFSET) | ((uint64_t)(handle) & ID_HANDLE_MASK))  //创建全局ID


//----------------------------------池管理函数------------------------------------------

static uint8_t next_poolID = 1;         //从1开始为有效池ID
#define MAX_POOLS 255                   //POOL_ID是uint8_t，最大支持255个池
static object_pool* global_pools[MAX_POOLS] = { NULL };     //全局池映射表

//根据全局ID获取指向对象地址
DrawObj* draw_obj_pool_get(DrawObj_Global_ID ID) {
    if (ID == INVALID_DRAW_ID) return NULL;

    //获取池ID和池内句柄
    POOL_ID pool_id = GET_POOLID_FROM_ID(ID);
    PoolHandle handle = GET_HANDLE_FROM_ID(ID);

    //校验池ID合法性
    if (pool_id == INVALID_POOL_ID || pool_id >= MAX_POOLS || global_pools[pool_id] == NULL) {
        printf("ERROR: Func: draw_obj_pool_get(). pool_id %u is illegal. DrawObj ID is %llu.\n", pool_id, ID);
        return NULL;
    }
    return (DrawObj*)obj_pool_getObj(global_pools[pool_id], handle);
}

//创建一个对象池。需要对象的大小、池的容量这两个参数
POOL_ID draw_obj_pool_create(size_t obj_size, uint32_t capacity) {
    if (next_poolID >= MAX_POOLS || obj_size <= 0 || capacity <= 0) {       //边界判断：池数量已满/无效参数
        return INVALID_POOL_ID;
    }

    //初始化对象池（使用最大代数位宽，自动对齐）
    object_pool* pool = init_object_pool(
        obj_size,
        capacity,
        MAX_GEN_BIT_WIDTH,  //使用24位代数（最大代数位长）
        0                   //0=自动使用系统最大对齐
    );
    if (!pool) { return INVALID_POOL_ID; }

    //分配池ID并注册到全局表
    POOL_ID new_pool_id = next_poolID;
    global_pools[new_pool_id] = pool;
    next_poolID++;

    return new_pool_id;
}

//分配一个槽，并返回该对象的全局ID
DrawObj_Global_ID draw_obj_pool_alloc(POOL_ID pool_id) {
    if (pool_id == INVALID_POOL_ID || pool_id >= MAX_POOLS || global_pools[pool_id] == NULL) {       //校验池ID合法性
        return INVALID_DRAW_ID;
    }
    PoolHandle handle = obj_pool_allocSlot(global_pools[pool_id]);       //分配句柄
    if (handle == INVALID_HANDLE) {
        printf("ERROR: Func: draw_obj_pool_alloc(). obj_pool_allocSlot filed.\n");
        return INVALID_DRAW_ID;
    }
    return MAKE_ID(handle, pool_id);        //组合生成全局ID并返回
}

//将一个对象从池中移出
void draw_obj_pool_free(DrawObj_Global_ID obj) {
    if (obj == INVALID_DRAW_ID) return;

    //解析池ID和句柄
    POOL_ID pool_id = GET_POOLID_FROM_ID(obj);
    PoolHandle handle = GET_HANDLE_FROM_ID(obj);

    if (pool_id == INVALID_POOL_ID || pool_id >= MAX_POOLS || global_pools[pool_id] == NULL) {    //合法性校验
        return;
    }
    obj_pool_freeObj(global_pools[pool_id], handle);    //释放对象
}


//-----------------------------------绘制对象的创建与释放函数-----------------------------

//初始化绘制对象的基类数据
void draw_obj_init(DrawObj_Global_ID obj, enum DrawObjType type, DrawObjFreeFunc free_self_func) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);          //通过全局ID获取对象指针
    if (!obj_ptr) return;

    obj_ptr->drawobj_type = type;
    obj_ptr->area = (Bounding_Box){ 0.0f };
    obj_ptr->transform = (Transform){ 0.0f };
    obj_ptr->parent = INVALID_DRAW_ID;
    obj_ptr->free_self = free_self_func;
    obj_ptr->is_dirty = true;

    vector_init(&obj_ptr->children, sizeof(DrawObj_Global_ID));
}

//释放对象（完整的绘制对象）。只释放该对象，不释放对象下的所有子对象。所以需要保证调用前已经将对象的子对象保存或转移
void draw_obj_free_self(DrawObj_Global_ID obj) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);          //通过全局ID获取对象指针
    if (!obj_ptr) return;

    if (obj_ptr->free_self) {
        obj_ptr->free_self(obj_ptr);
    }
    vector_destroy(&obj_ptr->children);        //注意，这里不释放子对象指针指向的对象，只释放存储子对象指针的动态数组
    draw_obj_pool_free(obj);
}

//释放该对象，以及递归地释放对象下的所有子对象
void draw_obj_free_all(DrawObj_Global_ID obj) {
    DrawObj* obj_ptr = draw_obj_pool_get(obj);
    if (!obj_ptr) return;

    //递归释放所有子对象
    int child_count = vector_get_size(&obj_ptr->children);
    for (int i = 0; i < child_count; i++) {
        DrawObj_Global_ID child_id = *(DrawObj_Global_ID*)vector_get_elem(&obj_ptr->children, i);    //取出子对象全局ID
        draw_obj_free_all(child_id);        //递归释放子对象
    }
    draw_obj_free_self(obj);                //释放自身
}