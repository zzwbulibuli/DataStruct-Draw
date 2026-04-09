#ifndef HASH_H
#define HASH_H

#include <string.h>

typedef struct HashNode {
	void* key;
	void* val;
	struct HashNode* next;
} HashNode;
typedef struct {
	HashNode** buckets;
	size_t buckets_size;		//哈希桶的个数（最好为质数）
	size_t count;				//哈希表中的有效元素的数量

	size_t(*hash_func)(const void* key);				//计算哈希值的哈希函数。因为具体实现中，不知道关键字的具体类型，需要创建方提供
	int (*key_compar)(const void* a, const void* b);	//比较两个关键字的函数。同样因为不知道关键字类型。比较函数默认约定：a大于b返回正值，等于返回零，小于返回负值
	void(*val_destory)(void* val);
	void(*key_destory)(void* key);
} HashTable;

//函数接口
HashTable* ht_create(size_t buckets_size,
	size_t(*hash_func)(const void*),
	int(*key_compar)(const void*, const void*),
	void(*val_destory)(void*),
	void(*key_destory)(void*));
void* ht_search(HashTable* ht, const void* key);					//查找关键字。如果关键字存在，则返回相应的值；否则返回NULL
int ht_insert(HashTable* ht, const void* key, const void* val);	//插入关键字
int ht_remove(HashTable* ht, const void* key);						//移除关键字
void ht_destroy(HashTable* ht);										//销毁哈希表

#endif // !HASH_H
