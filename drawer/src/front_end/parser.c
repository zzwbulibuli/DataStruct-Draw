#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "parser.h"
#include "ir.h"
#include "vector.h"

#define NODEVAL_SIZE 10			//节点值的字符序列长度暂时限定为9个字符（包含一个空字符）
static Token* cur_token = NULL;

//---------------------辅助函数前置声明---------------------------------------
static bool program(void);
static bool block(void);
static bool stmt_list(void);
static bool array(void);
static bool list(void);
static bool node(void);
static bool val_list(char*** nodevals, int* nodevals_size);
static bool childnode(void);
static bool deletenode(void);
static bool deletetree(void);
static bool coord(int** coordinate);
static void freenodevals(char*** nodevals, int nodevals_size);
static void isAllocaFalse(void* p);
static Token* advance_token(Token* cur);


//---------------------对外函数接口的实现------------------------------
bool Init_Parser(FILE* fp) {
	if (!init_lexer(fp)) return false;
	init_ir();
	return true;
}

bool Parser(void) {		//语法分析器
	if (!program()) return false;			//调用program
	return true;
}

//---------------------辅助函数---------------------------------------

static int block_num = -1;		//块的个数。初始化为-1，使得block_num从0开始计数。目前暂不考虑块的嵌套

static Token* advance_token(Token* cur) {
	if (cur != NULL) {
		freeToken(cur);          //释放当前 token
	}
	return getNextToken();       //返回下一个 token
}

static void isAllocaFalse(void* p) {
	if (p == NULL) {
		fprintf(stderr, "ERROR: Allocate Fail.\n");
		exit(EXIT_FAILURE);
	}
}

static bool program(void) {
	cur_token = advance_token(NULL);		//获取第一个token。不选择让block函数来主动获取token，而是让program来预读。因为program是循环调用block的
	while (1) {								//循环匹配多个块
		if (cur_token->type == token_eof) { return true; }
		if (!block()) return false;
	}
}

static bool block(void) {
	if (cur_token->type == token_lbrace) {			//当前token是左花括号，当前块开始，获取下一个token
		block_num++;
		cur_token = advance_token(cur_token);		//消耗当前token，来到下一个token
	}
	else if (cur_token->type == token_eof) { return true; }
	else { return false; }

	ir_new_group_start(block_num);
	if (!stmt_list()) return false;

	if (cur_token->type == token_rbrace) {			//当前token是右花括号，当前块结束，获取下一个token（该if判断会不会有点多余？）
		cur_token = advance_token(cur_token);		//消耗当前token，来到下一个token
	}
	else { return false; }

	ir_new_group_end(block_num);
	return true;
}

static bool stmt_list(void) {	//语句序列的识别。获取一个token，然后根据类型调用相关语句的识别函数
	while (1) {					//循环匹配多条语句
		if (cur_token->type == token_rbrace) return true;	//来到块结尾
		switch (cur_token->type) {
			case kw_array:
				if (!array()) return false;
				break;
			case kw_list:
				if (!list()) return false;
				break;
			case kw_node:
				if (!node()) return false;
				break;
			case kw_childnode:
				if (!childnode()) return false;
				break;
			case kw_deletenode:
				if (!deletenode()) return false;
				break;
			case kw_deletetree:
				if (!deletetree()) return false;
				break;
			default: return false;
		}
		cur_token = advance_token(cur_token);		//获取下一个token，因为当前token为分号
	}
}

static void freenodevals(char*** nodevals, int nodevals_size) {
	if (!nodevals || !(*nodevals)) return;		//检查是否为空指针
	for (int i = 0; i < nodevals_size; i++) { free((*nodevals)[i]); }
	free(*nodevals);
	*nodevals = NULL;
}

static bool array(void) {		//数组语句
	if (cur_token->type == kw_array) {
		cur_token = advance_token(cur_token);
		if (cur_token->type != token_lparen) { return false; }

		cur_token = advance_token(cur_token);		//判断是否为树的ID
		if (cur_token->type != token_num) { return false; }
		int id = cur_token->attribute.val;			//目前的id暂时只考虑数字

		cur_token = advance_token(cur_token);		//判断是否为逗号
		if (cur_token->type != token_comma) { return false; }

		cur_token = advance_token(cur_token);		//判断是否为数组的节点个数
		if (cur_token->type != token_num) { return false; }
		int size = cur_token->attribute.val;

		cur_token = advance_token(cur_token);		//判断是否为逗号
		if (cur_token->type != token_comma) { return false; }

		char** nodevals = NULL;						//谁持有谁释放。我持有就我释放
		int nodevals_size = 0;
		if (!val_list(&nodevals, &nodevals_size)) {	//不预读字符，让val_list来读取下一个字符
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		if (cur_token->type != token_rparen) {		//不需要读取下一个字符。val_list返回后，cur_token是预读字符
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		cur_token = advance_token(cur_token);
		if (cur_token->type != token_semicolon) {
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		ir_create_seq(block_num, id, SEQ_ARRAY, RECTANGLE, size, nodevals, nodevals_size);
		freenodevals(&nodevals, nodevals_size);
		return true;
	}
	else { return false; }
}

static bool list(void) {		//链表语句，和数组语句的分析过程几乎一致
	if (cur_token->type == kw_list) {
		cur_token = advance_token(cur_token);
		if (cur_token->type != token_lparen) { return false; }

		cur_token = advance_token(cur_token);		//判断是否为链表的ID
		if (cur_token->type != token_num) { return false; }
		int id = cur_token->attribute.val;			//目前的id暂时只考虑数字

		cur_token = advance_token(cur_token);		//判断是否为逗号
		if (cur_token->type != token_comma) { return false; }

		cur_token = advance_token(cur_token);		//判断是否为链表的节点个数
		if (cur_token->type != token_num) { return false; }
		int size = cur_token->attribute.val;

		cur_token = advance_token(cur_token);		//判断是否为逗号
		if (cur_token->type != token_comma) { return false; }

		char** nodevals = NULL;						//谁持有谁释放
		int nodevals_size = 0;
		if (!val_list(&nodevals, &nodevals_size)) {
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		if (cur_token->type != token_rparen) {
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		cur_token = advance_token(cur_token);
		if (cur_token->type != token_semicolon) {
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		ir_create_seq(block_num, id, SEQ_LIST, CIRCLE, size, nodevals, nodevals_size);
		freenodevals(&nodevals, nodevals_size);
		return true;
	}
	else { return false; }
}

static bool node(void) {		//树节点语句
	if (cur_token->type == kw_node) {
		cur_token = advance_token(cur_token);
		if (cur_token->type != token_lparen) { return false; }

		cur_token = advance_token(cur_token);		//判断是否为树的ID
		if (cur_token->type != token_num) { return false; }
		int id = cur_token->attribute.val;			//目前的id暂时只考虑数字

		cur_token = advance_token(cur_token);		//判断是否为逗号
		if (cur_token->type != token_comma) { return false; }

		//判断是否为节点值
		cur_token = advance_token(cur_token);
		if (cur_token->type != token_num && cur_token->type != token_chars) { return false; }
		char* nodeval = (char*)malloc(NODEVAL_SIZE * sizeof(char));		//分配节点值的字符序列。在翻译模块中，被free_tree函数给释放
		isAllocaFalse(nodeval);
		if (cur_token->type == token_num) { snprintf(nodeval, NODEVAL_SIZE, "%d", cur_token->attribute.val); }
		else {
			strncpy(nodeval, cur_token->attribute.str, NODEVAL_SIZE - 1);
			nodeval[NODEVAL_SIZE - 1] = '\0';		//补上空字符
		}

		cur_token = advance_token(cur_token);		//判断是否为右括号
		if (cur_token->type != token_rparen) {
			free(nodeval);
			return false;
		}

		cur_token = advance_token(cur_token);		//判断是否为分号
		if (cur_token->type != token_semicolon) {
			free(nodeval);
			return false;
		}

		ir_create_root(block_num, id, CIRCLE, nodeval);
		free(nodeval);
		return true;
	}
	else { return false; }
}

static bool val_list(char*** nodevals, int* nodevals_size) {	//节点的值列表的识别
	*nodevals_size = 0;
	int capacity = 10;
	*nodevals = (char**)malloc(capacity * sizeof(char*));
	isAllocaFalse(*nodevals);

	cur_token = advance_token(cur_token);		//获取下一个token
	while (1) {
		if (cur_token->type == token_rparen) { break; }
		if (cur_token->type != token_num && cur_token->type != token_chars) { return false; }		//由调用方来释放内存

		char* nodeval = (char*)malloc(NODEVAL_SIZE * sizeof(char));
		isAllocaFalse(nodeval);
		if (cur_token->type == token_num) { snprintf(nodeval, NODEVAL_SIZE, "%d", cur_token->attribute.val); }
		else {
			strncpy(nodeval, cur_token->attribute.str, NODEVAL_SIZE - 1);
			nodeval[NODEVAL_SIZE - 1] = '\0';	//补上空字符
		}

		if ((*nodevals_size) >= capacity) {		//判断是否需要扩容
			char** temp = (char**)realloc(*nodevals, 2 * capacity * sizeof(char*));
			isAllocaFalse(temp);
			*nodevals = temp;
			capacity *= 2;
		}
		(*nodevals)[(*nodevals_size)++] = nodeval;		//将节点值的字符序列挂到值列表上

		cur_token = advance_token(cur_token);			//获取下一个字符
	}

	char** temp = (char**)realloc(*nodevals, (*nodevals_size) * sizeof(char*));		//缩容
	isAllocaFalse(temp);
	*nodevals = temp;

	return true;
}

static bool childnode(void) {	//创建孩子节点的语句
	if (cur_token->type == kw_childnode) {
		cur_token = advance_token(cur_token);		//判断下一个token是否为左括号
		if (cur_token->type != token_lparen) { return false; }

		cur_token = advance_token(cur_token);		//判断一个token是否为树ID
		if (cur_token->type != token_num) { return false; }
		int id = cur_token->attribute.val;

		cur_token = advance_token(cur_token);		//判断一个token是否为逗号
		if (cur_token->type != token_comma) { return false; }

		//判断是否为坐标
		int* coordinate = (int*)malloc(2 * sizeof(int));
		isAllocaFalse(coordinate);
		if (!coord(&coordinate)) {
			free(coordinate);
			return false;
		}

		cur_token = advance_token(cur_token);	//需要主动读取下一个字符，因为coord函数不会读取“坐标单元”后的下一个token
		if (cur_token->type != token_comma) {	//判断是否是逗号
			free(coordinate);
			return false;
		}

		//判断是否是值列表
		char** nodevals = NULL;					//节点值列表
		int nodevals_size = 0;
		if (!val_list(&nodevals, &nodevals_size)) {
			free(coordinate);
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		if (cur_token->type != token_rparen) {	//判断是否是右括号，不需要主动获取下一个
			free(coordinate);
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		cur_token = advance_token(cur_token);	//判断下一个token是否是分号
		if (cur_token->type != token_semicolon) {
			free(coordinate);
			freenodevals(&nodevals, nodevals_size);
			return false;
		}

		ir_create_childnode(block_num, id, coordinate, nodevals, nodevals_size);
		free(coordinate);
		freenodevals(&nodevals, nodevals_size);
		return true;
	}
	else { return false; }
}

static bool deletenode(void) {
	if (cur_token->type == kw_deletenode) {
		cur_token = advance_token(cur_token);		//判断下一个token是否为左括号
		if (cur_token->type != token_lparen) { return false; }

		cur_token = advance_token(cur_token);		//判断一个token是否为树ID
		if (cur_token->type != token_num) { return false; }
		int id = cur_token->attribute.val;

		cur_token = advance_token(cur_token);		//判断一个token是否为逗号
		if (cur_token->type != token_comma) { return false; }

		//判断是否为坐标
		int* coordinate = (int*)malloc(2 * sizeof(int));
		isAllocaFalse(coordinate);
		if (!coord(&coordinate)) {
			free(coordinate);
			return false;
		}

		cur_token = advance_token(cur_token);	//需要主动读取下一个字符，因为coord函数不会读取“坐标单元”后的下一个token
		if (cur_token->type != token_rparen) {	//判断是否是右括号
			free(coordinate);
			return false;
		}

		cur_token = advance_token(cur_token);	//判断下一个token是否是分号
		if (cur_token->type != token_semicolon) {
			free(coordinate);
			return false;
		}

		ir_delete_node(block_num, id, coordinate);
		free(coordinate);
	}
	else { return false; }
}

static bool deletetree(void) {
	if (cur_token->type == kw_deletetree) {
		cur_token = advance_token(cur_token);		//判断下一个token是否为左括号
		if (cur_token->type != token_lparen) { return false; }

		cur_token = advance_token(cur_token);		//判断一个token是否为树ID
		if (cur_token->type != token_num) { return false; }
		int id = cur_token->attribute.val;

		cur_token = advance_token(cur_token);		//判断一个token是否为逗号
		if (cur_token->type != token_comma) { return false; }

		//判断是否为坐标
		int* coordinate = (int*)malloc(2 * sizeof(int));
		isAllocaFalse(coordinate);
		if (!coord(&coordinate)) {
			free(coordinate);
			return false;
		}

		cur_token = advance_token(cur_token);	//需要主动读取下一个字符，因为coord函数不会读取“坐标单元”后的下一个token
		if (cur_token->type != token_rparen) {	//判断是否是右括号
			free(coordinate);
			return false;
		}

		cur_token = advance_token(cur_token);	//判断下一个token是否是分号
		if (cur_token->type != token_semicolon) {
			free(coordinate);
			return false;
		}

		ir_delete_tree(block_num, id, coordinate);
		free(coordinate);
	}
	else { return false; }
}

static bool coord(int** coordinate) {		//坐标token的识别
	cur_token = advance_token(cur_token);	//判断下一个token是否是左括号
	if (cur_token->type != token_lparen) { return false; }

	cur_token = advance_token(cur_token);
	if (cur_token->type != token_num) { return false; }
	(*coordinate)[0] = cur_token->attribute.val;

	cur_token = advance_token(cur_token);
	if (cur_token->type != token_comma) { return false; }

	cur_token = advance_token(cur_token);
	if (cur_token->type != token_num) { return false; }
	(*coordinate)[1] = cur_token->attribute.val;

	cur_token = advance_token(cur_token);
	if (cur_token->type != token_rparen) { return false; }

	return true;
}