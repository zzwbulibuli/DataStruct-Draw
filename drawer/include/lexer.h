#ifndef LEXER_H
#define LEXER_H
#include <stdbool.h>
#include <stdio.h>

typedef enum {			//枚举token类型
	kw_array = 256,
	kw_list,
	kw_node,
	kw_childnode,
	kw_deletenode,
	kw_deletetree,
	token_num,			//数字
	token_chars,		//字符序列：字符串或字符
	token_id,			//标识符（暂不使用）
	token_lparen,		//左括号 ( 
	token_rparen,		//右括号 ) 
	token_lbrace,		//左花括号
	token_rbrace,		//右花括号
	token_semicolon,	//分号 ; 
	token_comma,		//逗号 , 
	token_coord,		//坐标 ( , )
	token_eof,			//文件末尾
	token_unknown,
} TokenType;

typedef struct {	//token结构定义
	TokenType type;	//token类型
	int line;		//行号
	union {
		int val;
		char* str;
	} attribute;	//token属性
} Token;


bool init_lexer(FILE* file_fp);
Token* getNextToken(void);
void freeToken(Token* token);
void destory_lexer(void);

#endif // !LEXER_H