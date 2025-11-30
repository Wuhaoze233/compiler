#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Token表
#define BEGIN_TOKEN 1
#define END_TOKEN 2
#define INTEGER_TOKEN 3
#define IF_TOKEN 4
#define THEN_TOKEN 5
#define ELSE_TOKEN 6
#define FUNCTION_TOKEN 7
#define READ_TOKEN 8
#define WRITE_TOKEN 9
#define IDENTIFIER_TOKEN 10
#define CONSTANT_TOKEN 11
#define EQUAL_TOKEN 12
#define NOT_EQUAL_TOKEN 13
#define LESS_EQUAL_TOKEN 14
#define LESS_TOKEN 15
#define GREATER_EQUAL_TOKEN 16
#define GREATER_TOKEN 17
#define MINUS_TOKEN 18
#define MULTIPLY_TOKEN 19
#define ASSIGN_TOKEN 20
#define LEFT_PAREN_TOKEN 21
#define RIGHT_PAREN_TOKEN 22
#define SEMICOLON_TOKEN 23
#define EOLN_TOKEN 24
#define EOF_TOKEN 25

// 最长Token长度和行长度
#define MAX_TOKEN_LEN 100
#define MAX_LINE_LEN 1000

// 文件指针和状态变量
FILE *input_file, *dyd_file, *err_file;
char current_line[MAX_LINE_LEN];
int line_number = 0;
int line_pos = 0;
int has_error = 0;

// 定义读写函数原型
void init_files(char *input_filename);
void close_files();
void write_token(int token_type, char *token_value);
void write_error(char *error_msg);

// Token类型扫描函数原型
int is_keyword(char *word);
int get_keyword_token(char *word);
int scan_identifier();
int scan_constant();
int scan_operator();
int scan_delimiter();
int scan_token();

// 主词法分析函数原型
void lexical_analyze();

// 初始化文件
void init_files(char *input_filename) {
    input_file = fopen(input_filename, "r");
    if (!input_file) {
        printf("错误：无法打开输入文件 %s\n", input_filename);
        exit(1);
    }
    
    // 创建输出文件名
    char dyd_filename[256], err_filename[256];
    strcpy(dyd_filename, input_filename);
    strcpy(err_filename, input_filename);
    
    char *dot = strrchr(dyd_filename, '.');
    if (dot) *dot = '\0';
    strcat(dyd_filename, ".dyd");
    dot = strrchr(err_filename, '.');
    if (dot) *dot = '\0';
    strcat(err_filename, ".err");
    
    dyd_file = fopen(dyd_filename, "w");
    err_file = fopen(err_filename, "w");
    
    if (!dyd_file || !err_file) {
        printf("错误：输出文件创建失败\n");
        exit(1);
    }
}

// 关闭所有文件防止内存泄漏
void close_files() {
    if (input_file) fclose(input_file);
    if (dyd_file) fclose(dyd_file);
    if (err_file) fclose(err_file);
}

// 向dyd中写token
void write_token(int token_type, char *token_value) {
    fprintf(dyd_file, "%s %d\n", token_value, token_type);
}

// 向err中写错误信息
void write_error(char *error_msg) {
    fprintf(err_file, "LINE:%d %s\n", line_number, error_msg);
    has_error = 1;
}

// 检查关键词
int is_keyword(char *word) {
    char *keywords[] = {
        "begin", "end", "integer", "if", "then", "else", 
        "function", "read", "write", NULL
    };
    
    for (int i = 0; keywords[i] != NULL; i++) {
        if (strcmp(word, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

// 获得关键词Token类型
int get_keyword_token(char *word) {
    if (strcmp(word, "begin") == 0) return BEGIN_TOKEN;
    if (strcmp(word, "end") == 0) return END_TOKEN;
    if (strcmp(word, "integer") == 0) return INTEGER_TOKEN;
    if (strcmp(word, "if") == 0) return IF_TOKEN;
    if (strcmp(word, "then") == 0) return THEN_TOKEN;
    if (strcmp(word, "else") == 0) return ELSE_TOKEN;
    if (strcmp(word, "function") == 0) return FUNCTION_TOKEN;
    if (strcmp(word, "read") == 0) return READ_TOKEN;
    if (strcmp(word, "write") == 0) return WRITE_TOKEN;
    return IDENTIFIER_TOKEN;
}

// 扫描标识符
int scan_identifier() {
    char token[MAX_TOKEN_LEN] = "";
    int pos = 0;
    int start_pos = line_pos;
    
    if (line_pos >= strlen(current_line) || !isalpha(current_line[line_pos])) {
        return 0;
    }
    
    token[pos++] = current_line[line_pos++];
    
    while (line_pos < strlen(current_line) && isalnum(current_line[line_pos])) {
        if (pos >= MAX_TOKEN_LEN - 1) {
            write_error("标识符超长");
            line_pos = start_pos; // 重置位置！！！
            return 0;
        }
        token[pos++] = current_line[line_pos++];
    }
    
    token[pos] = '\0';
    
    int token_type = is_keyword(token) ? get_keyword_token(token) : IDENTIFIER_TOKEN;
    write_token(token_type, token);
    return 1;
}

// 扫描常数
int scan_constant() {
    char token[MAX_TOKEN_LEN] = "";
    int pos = 0;
    int start_pos = line_pos;
    
    if (line_pos >= strlen(current_line) || !isdigit(current_line[line_pos])) {
        return 0;
    }
    
    token[pos++] = current_line[line_pos++];
    
    while (line_pos < strlen(current_line) && isdigit(current_line[line_pos])) {
        if (pos >= MAX_TOKEN_LEN - 1) {
            write_error("常数超长");
            line_pos = start_pos; // 重置位置！！！
            return 0;
        }
        token[pos++] = current_line[line_pos++];
    }
    
    token[pos] = '\0';
    
    write_token(CONSTANT_TOKEN, token);
    return 1;
}

// 扫描操作符
int scan_operator() {
    if (line_pos >= strlen(current_line)) {
        return 0;
    }
    
    int ch1 = current_line[line_pos];
    int ch2 = (line_pos + 1 < strlen(current_line)) ? current_line[line_pos + 1] : EOF;
    
    // 双字符操作符检查！
    if (ch2 != EOF) {
        if (ch1 == '<' && ch2 == '>') {
            write_token(NOT_EQUAL_TOKEN, "<>");
            line_pos += 2;
            return 1;
        }
        if (ch1 == '<' && ch2 == '=') {
            write_token(LESS_EQUAL_TOKEN, "<=");
            line_pos += 2;
            return 1;
        }
        if (ch1 == '>' && ch2 == '=') {
            write_token(GREATER_EQUAL_TOKEN, ">=");
            line_pos += 2;
            return 1;
        }
        if (ch1 == ':' && ch2 == '=') {
            write_token(ASSIGN_TOKEN, ":=");
            line_pos += 2;
            return 1;
        }
    }
    
    // 单字操作符
    switch (ch1) {
        case '=':
            write_token(EQUAL_TOKEN, "=");
            line_pos++;
            return 1;
        case '<':
            write_token(LESS_TOKEN, "<");
            line_pos++;
            return 1;
        case '>':
            write_token(GREATER_TOKEN, ">");
            line_pos++;
            return 1;
        case '-':
            write_token(MINUS_TOKEN, "-");
            line_pos++;
            return 1;
        case '*':
            write_token(MULTIPLY_TOKEN, "*");
            line_pos++;
            return 1;
        default:
            return 0;
    }
}

// 扫描分隔符
int scan_delimiter() {
    if (line_pos >= strlen(current_line)) {
        return 0;
    }
    
    int ch = current_line[line_pos];
    
    switch (ch) {
        case '(':
            write_token(LEFT_PAREN_TOKEN, "(");
            line_pos++;
            return 1;
        case ')':
            write_token(RIGHT_PAREN_TOKEN, ")");
            line_pos++;
            return 1;
        case ';':
            write_token(SEMICOLON_TOKEN, ";");
            line_pos++;
            return 1;
        default:
            return 0;
    }
}

// 单个Token扫描
int scan_token() {
    if (line_pos >= strlen(current_line)) {
        return 0;
    }
    
    int ch = current_line[line_pos];
    
    // 跳过空格
    if (isspace(ch)) {
        return 0;
    }
    
    // 不同类型Token扫描
    if (scan_identifier() || scan_constant() || scan_operator() || scan_delimiter()) {
        return 1;
    }
    
    // 异常处理
    char error_msg[100];
    sprintf(error_msg, "Invalid character '%c'", ch);
    write_error(error_msg);
    line_pos++; // 跳过非法字符
    return 1;
}

// 词法分析主函数
void lexical_analyze() {
    char line[MAX_LINE_LEN];
    
    // 读取每一行
    while (fgets(line, MAX_LINE_LEN, input_file)) {
        line_number++;
        
        // 移除换行符
        line[strcspn(line, "\r\n")] = '\0';
        
        // 跳过空白行
        if (strlen(line) == 0) {
            write_token(EOLN_TOKEN, "EOLN");
            continue;
        }
        
        // 加载当前行
        line_pos = 0;
        strcpy(current_line, line);
        
        while (line_pos < strlen(current_line)) {
            // 跳过空格符
            while (line_pos < strlen(current_line) && isspace(current_line[line_pos])) {
                line_pos++;
            }
            
            if (line_pos >= strlen(current_line)) break;
            
            if (!scan_token()) {
                break;
            }
        }
        
        // 在行末添加EOLN token
        write_token(EOLN_TOKEN, "EOLN");
    }
    
    // 在文件末添加EOF token
    write_token(EOF_TOKEN, "EOF");
}

// 主函数，传入文件名
int main(int argc, char *argv[]) {
    // 保证输入格式
    if (argc != 2) {
        printf("Usage: %s <input_file>\n", argv[0]);
        return 1;
    }
    
    init_files(argv[1]);
    lexical_analyze();
    close_files();
    
    if (!has_error) {
        printf("词法分析完成，未发现错误。\n");
    } else {
        printf("词法分析完成，存在错误。请检查.err文件。\n");
    }
    
    return 0;
}
