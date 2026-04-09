#include <stdbool.h>
#include <stdlib.h>                         //malloc、calloc、free声明在<stdlib.h>中
#include "hash.h"

HashTable* ht_create(size_t buckets_size,
    size_t(*hash_func)(const void*),
    int(*key_compar)(const void*, const void*),
    void(*val_destory)(void*),
    void(*key_destory)(void*)) {
    HashTable* ht = (HashTable*)malloc(sizeof(HashTable));
    if (!ht) return NULL;
    ht->buckets = (HashNode**)calloc(buckets_size, sizeof(HashNode*));      //分配桶数组
    if (!ht->buckets) {
        free(ht);
        return NULL;
    }
    ht->buckets_size = buckets_size;        //设置桶数组大小
    ht->count = 0;
    ht->hash_func = hash_func;              //设置哈希函数
    ht->key_compar = key_compar;
    ht->val_destory = val_destory;
    ht->key_destory = key_destory;

    return ht;
}

void* ht_search(HashTable* ht, const void* key) {
    if (!ht || !key) return NULL;

    size_t hash_val = ht->hash_func(key);
    size_t hash_idx = hash_val % ht->buckets_size;
    HashNode* cur = ht->buckets[hash_idx];
    while (cur) {
        if (ht->key_compar(key, cur->key) == 0)
            return cur->val;
        cur = cur->next;
    }
    return NULL;
}

int ht_insert(HashTable* ht, const void* key, const void* val) {     //如果关键字已存在，则更新值。否则插入该新关键字。如果插入失败，返回-1；如果更新，返回0；如果插入，返回1
    if (!ht || !key) return -1;

    size_t hash_val = ht->hash_func(key);
    size_t hash_idx = hash_val % ht->buckets_size;
    HashNode* cur = ht->buckets[hash_idx];
    while (cur) {
        if (ht->key_compar(key, cur->key) == 0) {       //关键字已存在
            if (ht->val_destory)
                ht->val_destory(cur->val);              //由于值是指针类型，被替换的话，需要释放掉旧的值。当然有可能新的val就是在旧的val上更改了而已。所以要看具体情况
            cur->val = val;
            return 0;               //更新返回0
        }
        cur = cur->next;
    }

    HashNode* hn = (HashNode*)malloc(sizeof(HashNode));
    if (!hn) return -1;
    hn->key = key;
    hn->val = val;
    hn->next = ht->buckets[hash_idx];
    ht->buckets[hash_idx] = hn;
    ht->count++;                    //新增一个哈希元素
    return 1;                       //插入返回1
}

int ht_remove(HashTable* ht, const void* key) {         //删除成功返回1；失败返回-1
    if (!ht || !key) return -1;

    size_t hash_val = ht->hash_func(key);
    size_t hash_idx = hash_val % ht->buckets_size;
    HashNode* cur = ht->buckets[hash_idx];
    HashNode* pre = NULL;
    while (cur) {
        if (ht->key_compar(key, cur->key) == 0) {       //找到元素
            if (!pre)               //pre为NULL，表示是当前元素是头节点
                ht->buckets[hash_idx] = cur->next;
            else
                pre->next = cur->next;

            if (ht->val_destory)
                ht->val_destory(cur->val);
            if (ht->key_destory)
                ht->key_destory(cur->key);

            free(cur);
            ht->count--;
            return 1;
        }
        pre = cur;
        cur = cur->next;
    }
    return -1;
}

void ht_destroy(HashTable* ht) {
    if (!ht) return;

    for (int i = 0; i < ht->buckets_size; i++) {
        HashNode* cur = ht->buckets[i];
        while (cur) {									//如果指向的节点非空节点
            HashNode* temp = cur;						//用一个临时指针来暂存
            cur = cur->next;
            if (ht->key_destory)
                ht->key_destory(temp->key);
            if (ht->val_destory)
                ht->val_destory(temp->val);
            free(temp);
        }
    }
    free(ht->buckets);
    free(ht);
}