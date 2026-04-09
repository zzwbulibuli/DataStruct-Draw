#include "parser.h"
#include "converter.h"
#include "svg_generator.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>


#define OUTPUT_SVG_FILE  "output.svg"       //输出的SVG文件名
#define INPUT_SRC_FILE   "test.txt"         //输入的源码文件名

int main(void) {
    //打开输入源代码文件
    FILE* src_fp = fopen(INPUT_SRC_FILE, "r");
    if (!src_fp) {
        printf("ERROR: File to open file: %s\n", INPUT_SRC_FILE);
        return -1;
    }

    //初始化并执行语法分析
    if (!Init_Parser(src_fp)) {
        printf("Error: Syntax Analysis initial Failed\n");
        fclose(src_fp);
        return -1;
    }
    if (!Parser()) {
        printf("Error: Syntax Analysis Failed\n");
        fclose(src_fp);
        return -1;
    }
    fclose(src_fp);     //解析完成，关闭源文件

    //IR转换为SVG画布对象
    DrawObj_Global_ID canvas_id = convert_ir_groups_to_svgCanvas();
    if (canvas_id == INVALID_DRAW_ID) {
        printf("Error: IR Convert To Canvas Failed\n");
        return -1;
    }

    //初始化SVG生成器
    if (!init_svg_generator()) {
        printf("Error: SVG Generator initial Failed\n");
        return -1;
    }

    //生成SVG代码 
    char* svg_content = svg_render_for_canvas(canvas_id);
    if (!svg_content) {
        printf("Error: SVG code generate Failed\n");
        return -1;
    }

    //将SVG写入文件
    FILE* svg_fp = fopen(OUTPUT_SVG_FILE, "w");
    if (!svg_fp) {
        printf("Error: Cannot Create SVG File %s\n", OUTPUT_SVG_FILE);
        return -1;
    }
    fputs(svg_content, svg_fp);
    fclose(svg_fp);

    printf("Success: Create SVG File: %s\n", OUTPUT_SVG_FILE);
    return 0;
}