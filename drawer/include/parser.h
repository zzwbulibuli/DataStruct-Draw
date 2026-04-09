#ifndef PARSER_H
#define PARSER_H

#include "lexer.h"

/**
 *@brief 初始化语法分析器
 *@param fp 文件指针，文件是需要翻译的源代码文件
 */
bool Init_Parser(FILE* fp);

/**
 *@brief 调用语法分析器
 */
bool Parser(void);

#endif // !PARSER_H
