#include "hash.h"
#include "lexer.h"
#include <stdint.h>			//使用了intptr_t
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>


/*
未完成：
	所有malloc后添加NULL检查
	回退字符若为\n，需line--。不过由于目前只回退单个字符，不会发生这种情况。如果以后支持标识符跨行、字符串跨行，可能会回退\n。
	把 “直接exit” 改成返回 “NULL+全局错误码”
	浮点数截断的错误消息返回未处理（getNumToken()内）
	getCharsToken的 “空字符串提示日志” 未处理
	使用哨兵作为缓冲区中有效数据的末尾标记，前提是假定-1（EOF的一般实现）截断为char后的0xff不会是有效字符，否则应该使用长度作为边界判断。这里假定如此。
	xxxxxxxxx
使用方案：
	没有使用词素开始指针lexemebegin，而是直接将每个字符读入到词素缓冲区中。目前，我们只在 getCharsToken() 中使用了词素缓冲区：str[8]。
*/




//------------哈希表部分。哈希表的关键字为字符串，值为关键字的类型------------
static HashTable* keywords = NULL;		//定义一个关键字哈希表

//定义回调函数
size_t hashfunc(const void* key) {
	const char* str = (const char*)key;	//将参数赋值到正确类型的一个变量上，方便后续代码编写
	unsigned int hash_val = 0;
	int cur = 0;
	while (cur = *str++) {				//*str++表示先解引用str，将字符赋值给int类型变量cur，这是将字符的值赋值给cur。然后递增str指针，指向下一个字符
		hash_val += (hash_val << 5) + hash_val + cur;		//左移<<运算符的优先级低于+
	}
	return (size_t)hash_val;
}
int key_compar(const void* a, const void* b) {
	const char* str_a = a;
	const char* str_b = b;
	while (*str_a || *str_b) {
		if (*str_a != *str_b) return -1;	//不相等就返回-1
		str_a++;
		str_b++;
	}
	if (*str_a == *str_b) return 0;		//都为空字符，则相等
	return -1;
}
void key_destory(void* key) {		//关键字名字字符串的释放。我们不需要释放val
	free((char*)key);
}

//创建关键字哈希表
static void init_keywords(void) {
	keywords = ht_create(11, hashfunc, key_compar, NULL, key_destory);

	typedef struct {
		const char* keyword;
		TokenType type;
	} KeywordMap;		//关键字映射表，集中管理所有关键字，便于扩展和管理
	KeywordMap kws[] = {
		{"array", kw_array},
		{"list", kw_list},
		{"node", kw_node},
		{"childnode", kw_childnode},
		{"deletenode", kw_deletenode},
		{"deletetree", kw_deletetree}
	};
	int keyword_count = sizeof(kws) / sizeof(KeywordMap);		//将数组大小通过通用计算来得到，便于扩展

	for (int i = 0; i < keyword_count; i++) {
		char* kw_copy = (char*)malloc(strlen(kws[i].keyword) + 1);	//为哈希关键字分配独立内存，而不是直接使用函数内的局部变量的数据
		strcpy(kw_copy, kws[i].keyword);
		void* val = (void*)(intptr_t)kws[i].type;		//将枚举类型的类型值（整型）强制类型转换为 “无效指针类型” ，直接存储值。（用intptr_t避免类型警告）

		if (ht_insert(keywords, kw_copy, val) == -1) {
			fprintf(stderr, "Failed to insert keyword: %s\n", kws[i].keyword);		//插入错误，将错误信息写入到stderr文件中
			free(kw_copy);
			exit(EXIT_FAILURE);
		}
	}
}




//----------------输入管理模块---------------------------------------
#define BUF_SIZE 1024		//缓冲区大小
#define DOUBLE_BUF_SIZE	2*BUF_SIZE
#define SENTINEL (EOF)		//使用哨兵标记输入缓冲区的有效数据的末尾（可能是缓冲区末尾，也可能是文件末尾）
#define ID_MAX_SIZE (16)		//标识符类型的最大字符数（加括号是为了避免优先级问题）
#define Chars_MAX_SIZE (8)		//字符序列类型的最大字符数

static FILE* fp = NULL;
static char input_buf[DOUBLE_BUF_SIZE + 1];	//使用双缓冲区，+1表示预留给哨兵
static int buf_idx = 0;						//指向缓冲区的指针
static int unget_char_buf;					//仅允许单个字符的回退。目前只需要回退一个字符，需要回退更多字符就使用更大的字符数组。使用int类型是为了存储回退的EOF
static bool has_unget = false;				//如果为真，表示有一个被回退的字符
static int line = 1;						//行号

//将文件读入到缓冲区，要求缓冲区为空，但不做检查
static int read_file_to_buf(int begin) {	//begin表示需要写入的缓冲区的开始位置
	if (!fp) return 0;						//没有文件
	int readsize = fread(input_buf + begin, 1, BUF_SIZE, fp);
	buf_idx = begin;						//设置指针指向缓冲区开头
	if (readsize == 0) {
		input_buf[begin] = SENTINEL;		//将缓冲区设置为无效
		return 0;							//没有读取到字符
	}
	input_buf[begin + readsize] = SENTINEL;	//有效数据末尾放入哨兵，标识缓冲区末尾
	return readsize;
}

static int get_char(void) {			//返回值为int类型，因为需要返回EOF表示文件结尾。EOF为int类型的-1
	if (has_unget) {
		has_unget = false;
		return unget_char_buf;
	}
	if (input_buf[buf_idx] == SENTINEL) {
		int readsize;											//从文件中所读字符数量
		if (buf_idx > BUF_SIZE) readsize = read_file_to_buf(0);	//说明位于第二个缓冲区，第一个缓冲区的哨兵的索引最大为BUF_SIZE
		else readsize = read_file_to_buf(BUF_SIZE);				//位于第一个缓冲区
		if (readsize == 0) return EOF;							//可能是文件末尾。只有在遇到哨兵且下次读取的字符个数为0时才表可能来到了文件末尾
	}
	return (int)(unsigned char)input_buf[buf_idx++];			//无符号类型，避免符号扩展
}

static void unget_char(int c) { 	//回退一个字符。参数为int类型，和get_char匹配
	if (has_unget) {
		fprintf(stderr, "Error at line %d: double unget char.\n", line);
		exit(EXIT_FAILURE);
	}
	unget_char_buf = c;					//c可能会是EOF（-1）
	has_unget = true;
}

static int cur_char_loc(void) {		//当前字符的位置
	return buf_idx - 1;				//减1
}



//----------------辅助函数模块--------------------------------------
static void skipComment(void) {			//跳过注释，返回第一个非注释字符
	int c;
	if ((c = get_char()) != '/') {
		fprintf(stderr, "Error at line %d: comment lack of a /.", line);
		exit(EXIT_FAILURE);
	}
	while ((c = get_char()) != '\n');
	line++;
}

static int skip(void) {		//跳过空白符和注释，返回第一个非空白也非注释字符（EOF表示文件结束）
	int c;								//使用整型，避免将EOF截断，导致与0xff冲突
	while ((c = get_char()) != EOF) {
		if (c == ' ' || c == '\t') continue;
		else if (c == '\n') line++;
		else if (c == '/') skipComment();
		else return c;
	}
	return EOF;
}

static bool isdigit(char c) {
	return (c >= '0' && c <= '9');
}

static bool isletter(char c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

//判断一个标识符是否是关键字
static TokenType isKeyword(const char* id) {	//判断当前标识符是否是关键字。如果是，则返回关键字类型；不是则返回标识符类型
	if (!keywords || !id) return token_id;
	void* val = ht_search(keywords, id);
	if (val == NULL) {							//不是关键字
		return token_id;
	}
	return (TokenType)(intptr_t)val;			//用intptr_t避免类型警告
}

static Token* getCharsToken(Token* token, char quote) {		//quote是引号，需要匹配的右引号
	char* str = malloc((Chars_MAX_SIZE + 1) * sizeof(char));
	unsigned char str_idx = 0;

	int c = get_char();
	unsigned char str_size = (quote == '\"') ? Chars_MAX_SIZE : 1;		//字符串的大小
	while (str_idx < str_size && c != quote/* && (isletter(c) || isdigit(c))*/) {
		str[str_idx++] = c;
		c = get_char();
	}
	str[str_idx] = '\0';	//插入空字符。注意，str_idx有可能为0，也即无字符的情况，我们允许这种情况。但可加日志提示 “空字符串” 
	if (c == quote) {
		token->type = token_chars;
		token->attribute.str = str;		//联合的使用需要指明成员
		return token;
	}						//无需回退字符

	unget_char(c);			//需要多读的回退字符，可能回退的是EOF
	if (quote == '\'' || str_idx < str_size)
		fprintf(stderr, "Error at line %d: lack of %c in the right end of string.\n", line, quote);	//判断为缺少相应的右引号
	else
		fprintf(stderr, "Error at line %d: string length beyond max length.\n", line);				//超出长度限制
	free(str);				//释放字符串
	free(token);			//错误，释放token
	exit(EXIT_FAILURE);
}

//获取标识符类型的token
static Token* getIdToken(Token* token, char first) {
	char* str = malloc((ID_MAX_SIZE + 1) * sizeof(char));
	unsigned char str_idx = 0;

	str[str_idx++] = first;
	int c = get_char();
	while (str_idx < ID_MAX_SIZE && (isletter(c) || isdigit(c))) {
		str[str_idx++] = c;
		c = get_char();
	}
	str[str_idx] = '\0';
	if (isletter(c) || isdigit(c)) {	//预读的字符是数字或字母，说明标识符长度超出限制
		free(str);						//释放字符串
		fprintf(stderr, "Error at line %d: identify length beyond max length.\n", line);
		exit(EXIT_FAILURE);				//识别错误，无需回退
	}
	unget_char(c);						//回退字符
	token->type = isKeyword(str);
	if (token->type == token_id)
		token->attribute.str = str;		//如果是标识符，属性值设置为标识符字本身。是关键字则保持为val类型的0
	else
		free(str);						//关键字类型不需要str了
	return token;
}

//获取数字类型的token
static Token* getNumToken(Token* token, char first_ch) {
	int c = first_ch;
	int val = 0;
	do {					//转换为数值
		val = (val << 3) + val + val + c - '0';
		c = get_char();
	} while (isdigit(c));
	if (c == '.') {			//如果是浮点数，将浮点数截断小数部分。可以的话，通过文件返回消息：“line：xxx，a float invert to integer.”
		do c = get_char();
		while (isdigit(c));
	}
	unget_char(c);			//回退多读的一个字符，可能是EOF
	token->attribute.val = val;
	token->type = token_num;
	return token;
}



//-----------------对外函数接口的实现-------------------------------------
bool init_lexer(FILE* file_fp) {	//创建一个词法分析器模块。目前主要是创建关键字哈希表
	if (!file_fp) return false;
	fp = file_fp;
	init_keywords();
	read_file_to_buf(0);			//首先读入一次到缓冲区中
	return true;
}

Token* getNextToken(void) {
	Token* newtoken = (Token*)malloc(sizeof(Token));
	newtoken->attribute.val = 0;
	int c = skip();		//声明为整形，为了接收EOF
	newtoken->line = line;

	if (c == EOF) {					//文件末尾
		newtoken->type = token_eof;
		return newtoken;
	}

	switch (c) {						//单字符token类型
		case '(':
			newtoken->type = token_lparen; return newtoken;
		case ')':
			newtoken->type = token_rparen; return newtoken;
		case '{':
			newtoken->type = token_lbrace; return newtoken;
		case '}':
			newtoken->type = token_rbrace; return newtoken;
		case ';':
			newtoken->type = token_semicolon; return newtoken;
		case ',':
			newtoken->type = token_comma; return newtoken;
	}
	if (isdigit(c)) return getNumToken(newtoken, c);
	if (isletter(c)) return getIdToken(newtoken, c);	//暂不允许_开头的标识符
	if (c == '\'' || c == '\"') return getCharsToken(newtoken, c);

	newtoken->type = token_unknown;						//来到这里，说明是未定义token
	return newtoken;
}

void freeToken(Token* token) {
	if (token->type == token_chars || token->type == token_id) {
		free(token->attribute.str);
	}
	free(token);
}

void destory_lexer(void) {
	ht_destroy(keywords);
}