#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

// 要用到的结构体
// Token结构体
typedef struct {
    char value[100];
    int type;
    int line_number;
} Token;

// 变量结构体
typedef struct {
    char name[16];     // vname: 变量名
    char vproc[16];    // vproc: 所属过程
    int vkind;         // vkind: 0-变量, 1-形参
    int vtype;         // vtype: 变量类型
    int vlev;          // vlev: 变量层次
    int vadr;          // vadr: 变量在变量表中的位置
    int line_declared; // 声明行号
} Variable;

// 过程结构体
typedef struct {
    char name[16]; // pname: 过程名
    int ptype;     // ptype: 过程类型
    int plev;      // plev: 过程层次
    int fadr;      // fadr: 第一个变量在变量表中的位置
    int ladr;      // ladr: 最后一个变量在变量表中的位置
} Procedure;

// 符号结构体
typedef struct {
    char name[100];
    int type;
    int line_declared;
} Symbol;

// 文件指针和状态变量
Token current_token;
FILE* err_file;
FILE* var_file;
FILE* pro_file;
Token* tokens = NULL;
int token_count = 0;
int current_token_index = 0;
int has_error_reported = 0;

// 符号表
Symbol symbol_table[100];
int symbol_count = 0;

// 变量表和过程表
Variable var_table[200];
int var_count = 0;
Procedure pro_table[50];
int pro_count = 0;

// 当前状态的上下文
char current_proc[16] = "main"; // 当前过程名
int current_level = 0;          // 当前层次
int current_proc_var_start = 0; // 当前过程的第一个变量索引

// 每个非终结符对应的函数
void expression();
void get_next_token();
void sub_program();
void execution_statement_list();
void declaration_statement_list();
void execution_statement();

// 对下一个Token的分析函数
Token peek_token();

// 输出
void output_var_table(const char* filename);
void output_pro_table(const char* filename);

void report_error(const char* msg, int line) {
    if (err_file)
        fprintf(err_file, "LINE:%d %s\n", line, msg);
    has_error_reported = 1;
}

// 同步函数
void synchronize() {
    get_next_token();
    while (current_token.type != EOF_TOKEN) {
        switch (current_token.type) {
        case SEMICOLON_TOKEN:
            get_next_token();
            return;
        case END_TOKEN:
        case IF_TOKEN:
        case READ_TOKEN:
        case WRITE_TOKEN:
        case BEGIN_TOKEN:
        case INTEGER_TOKEN:
            return;
        default:
            get_next_token();
        }
    }
}

// 符合预期类型则匹配并获取下一个Token
int match(int expected_type) {
    if (current_token.type == expected_type) {
        get_next_token();
        return 1;
    }
    return 0;
}

// 向前看一个token
Token peek_token() {
    if (current_token_index < token_count) {
        return tokens[current_token_index];
    }
    // 若到达底则返回 EOF token
    Token eof_token;
    strcpy(eof_token.value, "EOF");
    eof_token.type = EOF_TOKEN;
    eof_token.line_number =
        (token_count > 0) ? tokens[token_count - 1].line_number : 1;
    return eof_token;
}

// 符号表操作函数
void add_symbol(const char* name, int type, int line) {
    for (int i = 0; i < symbol_count; i++) {
        if (strcmp(symbol_table[i].name, name) == 0) {
            char msg[200];
            sprintf(msg, "Semantic Error: Variable '%s' redefined.",
                    name); // 添加重定义错误
            report_error(msg, line);
            return;
        }
    }
    if (symbol_count < 100) {
        strcpy(symbol_table[symbol_count].name, name);
        symbol_table[symbol_count].type = type;
        symbol_table[symbol_count].line_declared = line;
        symbol_count++;
    }
}

// 变量表操作函数
// 若重定义则返回0，否则添加并返回1
int add_variable(const char* name, int vkind, int vtype, int line) {
    // 添加/重定义检查
    for (int i = current_proc_var_start; i < var_count; i++) {
        if (strcmp(var_table[i].name, name) == 0 &&
            strcmp(var_table[i].vproc, current_proc) == 0) {
            char msg[200];
            sprintf(msg, "Semantic Error: Variable '%s' redefined.", name);
            report_error(msg, line);
            return 0;
        }
    }

    if (var_count < 200) {
        strncpy(var_table[var_count].name, name, 15);
        var_table[var_count].name[15] = '\0';
        strncpy(var_table[var_count].vproc, current_proc, 15);
        var_table[var_count].vproc[15] = '\0';
        var_table[var_count].vkind = vkind;
        var_table[var_count].vtype = vtype;
        var_table[var_count].vlev = current_level;
        var_table[var_count].vadr =
            var_count - current_proc_var_start; // 相对当前过程的第一个变量而言
        var_table[var_count].line_declared = line;
        var_count++;
        return 1;
    }
    return 0;
}

// 过程表操作函数
void add_procedure(const char* name, int ptype, int var_start, int var_end) {
    if (pro_count < 50) {
        strncpy(pro_table[pro_count].name, name, 15);
        pro_table[pro_count].name[15] = '\0';
        pro_table[pro_count].ptype = ptype;
        pro_table[pro_count].plev = current_level;
        pro_table[pro_count].fadr = var_start;
        pro_table[pro_count].ladr = var_end;
        pro_count++;
    }
}

// 检查标识符是否已声明
void check_declared(const char* name, int line) {
    for (int i = 0; i < symbol_count; i++)
        if (strcmp(symbol_table[i].name, name) == 0)
            return;
    char msg[200];
    sprintf(msg, "Semantic Error: Variable '%s' is not declared.", name);
    report_error(msg, line);
}

/* 语法分析函数 */
// 标识符处理
void identifier() {
    if (current_token.type == IDENTIFIER_TOKEN) {
        check_declared(current_token.value, current_token.line_number);
        match(IDENTIFIER_TOKEN);
    } else {
        report_error("Syntax Error: Expected an identifier",
                     current_token.line_number);
    }
}

// 因子处理
void factor() {
    if (current_token.type == IDENTIFIER_TOKEN) {
        check_declared(current_token.value, current_token.line_number);
        get_next_token();
        if (match(LEFT_PAREN_TOKEN)) {
            expression();
            if (!match(RIGHT_PAREN_TOKEN))
                report_error("Syntax Error: Missing ')'",
                             current_token.line_number); // 左右括号不匹配
        }
    } else if (match(CONSTANT_TOKEN)) {
    } else if (match(LEFT_PAREN_TOKEN)) {
        expression();
        if (!match(RIGHT_PAREN_TOKEN))
            report_error("Syntax Error: Missing ')'",
                         current_token.line_number); // 左右括号不匹配
    } else {
        report_error("Syntax Error: Invalid factor", current_token.line_number);
        synchronize();
    }
}

// 项处理
void term() {
    factor();
    while (match(MULTIPLY_TOKEN)) {
        factor();
    }
}

// 表达式处理
void expression() {
    if (match(MINUS_TOKEN))
        ;
    term();
    while (match(MINUS_TOKEN)) {
        term();
    }
}

// 关系运算符处理
void relational_operator() {
    if (current_token.type >= EQUAL_TOKEN &&
        current_token.type <= GREATER_TOKEN)
        get_next_token();
    else
        report_error("Syntax Error: Invalid relational operator",
                     current_token.line_number);
}

// 条件表达式处理
void conditional_expression() {
    expression();
    relational_operator();
    expression();
}

// 条件语句处理
void conditional_statement() {
    match(IF_TOKEN);
    conditional_expression();
    if (!match(THEN_TOKEN)) {
        report_error("Syntax Error: Missing 'then'", current_token.line_number);
        synchronize();
        return;
    } // 缺失 then
    execution_statement();
    // then 后的执行语句已处理完毕
    if (current_token.type == SEMICOLON_TOKEN) {
        match(SEMICOLON_TOKEN);
    } // 缺失分号
    if (current_token.type == ELSE_TOKEN) {
        int else_line = current_token.line_number;
        match(ELSE_TOKEN);

        int is_valid_statement_start = 0;
        switch (current_token.type) {
        case READ_TOKEN:
        case WRITE_TOKEN:
        case IF_TOKEN:
        case BEGIN_TOKEN:
            is_valid_statement_start = 1;
            break;
        case IDENTIFIER_TOKEN: {
            /* 
            跳过 EOLN，向前查看标识符之后的实际下一个符号。
            若是赋值符号 ':=' 或是左括号 '('（函数调用）则视为合法的执行语句起始
             */
            
            int peek_index = current_token_index;
            while (peek_index < token_count &&
                   tokens[peek_index].type == EOLN_TOKEN) {
                peek_index++;
            }
            if (peek_index < token_count &&
                tokens[peek_index].type == ASSIGN_TOKEN) {
                is_valid_statement_start = 1;
            }
            break;
        }
        default:
            // 对于其他类型的token，不是合法的语句起始
            is_valid_statement_start = 0;
            break;
        }

        if (is_valid_statement_start) {
            execution_statement();
        } else {
            // 这是一个错误。报告它，但不要消耗当前的token。
            // 这留给 'sub_program' 函数去发现并报告缺失 'end'。
            report_error("Syntax Error: After 'else' missing sentences", else_line);
        }
    }
}

// 赋值语句处理
void assignment_statement() {
    identifier();
    if (!match(ASSIGN_TOKEN)) {
        report_error("Syntax Error: Missing ':='", current_token.line_number);
        synchronize();
        return;
    }
    expression();
}
// 读语句处理
void read_statement() {
    match(READ_TOKEN);
    if (!match(LEFT_PAREN_TOKEN)) {
        report_error("Syntax Error: Missing '('", current_token.line_number);
        synchronize();
        return;
    }
    identifier();
    if (!match(RIGHT_PAREN_TOKEN)) {
        report_error("Syntax Error: Missing ')'", current_token.line_number);
        synchronize();
        return;
    }
}
// 写语句处理
void write_statement() {
    match(WRITE_TOKEN);
    if (!match(LEFT_PAREN_TOKEN)) {
        report_error("Syntax Error: Missing '('", current_token.line_number);
        synchronize();
        return;
    }
    identifier();
    if (!match(RIGHT_PAREN_TOKEN)) {
        report_error("Syntax Error: Missing ')'", current_token.line_number);
        synchronize();
        return;
    }
}

// 执行语句处理
void execution_statement() {
    if (current_token.type == READ_TOKEN)
        read_statement();
    else if (current_token.type == WRITE_TOKEN)
        write_statement();
    else if (current_token.type == BEGIN_TOKEN)
        sub_program();
    else if (current_token.type == IDENTIFIER_TOKEN)
        assignment_statement();
    else if (current_token.type == IF_TOKEN)
        conditional_statement();
    else {
        report_error("Syntax Error: Invalid execution statement",
                     current_token.line_number);
        synchronize();
    }
}

// 执行语句列表处理
void execution_statement_list() {
    while (1) {
        int is_statement_start = 0;
        switch (current_token.type) {
        case READ_TOKEN:
        case WRITE_TOKEN:
        case BEGIN_TOKEN:
        case IF_TOKEN:
            is_statement_start = 1;
            break;
        case IDENTIFIER_TOKEN: {
            // 跳过 EOLN token 以找到实际的下一个 token
            int peek_idx = current_token_index;
            while (peek_idx < token_count &&
                   tokens[peek_idx].type == EOLN_TOKEN) {
                peek_idx++;
            }
            if (peek_idx < token_count &&
                tokens[peek_idx].type == ASSIGN_TOKEN) {
                is_statement_start = 1;
            }
            break;
        }
        }
        if (!is_statement_start)
            break;

        execution_statement();

        if (!match(SEMICOLON_TOKEN)) {
            if (current_token.type != END_TOKEN &&
                current_token.type != EOF_TOKEN) {
                break;
            }
        }
    }
}

// 函数体处理
void function_body() { sub_program(); }

// 声明语句处理
void declaration_statement() {
    match(INTEGER_TOKEN);
    if (current_token.type == FUNCTION_TOKEN) {
        match(FUNCTION_TOKEN);
        char func_name[16];
        strncpy(func_name, current_token.value, 15);
        func_name[15] = '\0';
        add_symbol(func_name, FUNCTION_TOKEN, current_token.line_number);
        match(IDENTIFIER_TOKEN);
        if (!match(LEFT_PAREN_TOKEN)) {
            report_error("Syntax Error: Missing '('",
                         current_token.line_number);
            return;
        }

        // 保存当前上下文
        char old_proc[16];
        int old_level = current_level;
        int old_var_start = current_proc_var_start;
        strncpy(old_proc, current_proc, 15);
        old_proc[15] = '\0';

        // 设置新过程上下文
        strncpy(current_proc, func_name, 15);
        current_proc[15] = '\0';
        current_level++;
        current_proc_var_start = var_count;

        // 添加形参
        if (add_variable(current_token.value, 1, INTEGER_TOKEN,
                         current_token.line_number)) {
            add_symbol(current_token.value, IDENTIFIER_TOKEN,
                       current_token.line_number);
        }
        match(IDENTIFIER_TOKEN);
        if (!match(RIGHT_PAREN_TOKEN)) {
            report_error("Syntax Error: Missing ')'",
                         current_token.line_number);
            return;
        }
        if (!match(SEMICOLON_TOKEN)) {
            report_error("Syntax Error: Missing ';' after function signature",
                         current_token.line_number);
        }

        function_body();

        // 将过程添加到过程表
        // fadr 和 ladr 是变量表中的绝对索引
        int proc_var_end = (var_count > current_proc_var_start)
                               ? var_count - 1
                               : current_proc_var_start - 1;
        add_procedure(func_name, INTEGER_TOKEN, current_proc_var_start,
                      proc_var_end);

        // 恢复旧上下文
        strncpy(current_proc, old_proc, 15);
        current_proc[15] = '\0';
        current_level = old_level;
        current_proc_var_start = old_var_start;
    } else {
        // 添加变量
        if (add_variable(current_token.value, 0, INTEGER_TOKEN,
                         current_token.line_number)) {
            add_symbol(current_token.value, IDENTIFIER_TOKEN,
                       current_token.line_number);
        }
        match(IDENTIFIER_TOKEN);
    }
}

// 声明语句列表处理
void declaration_statement_list() {
    while (current_token.type == INTEGER_TOKEN) {
        int line_of_declaration = tokens[current_token_index - 1].line_number;
        declaration_statement();
        if (!match(SEMICOLON_TOKEN)) {
            if (current_token.type != BEGIN_TOKEN &&
                current_token.type != INTEGER_TOKEN) {
                report_error(
                    "Syntax Error: Missing ';' after declaration block",
                    line_of_declaration);
                return;
            }
        }
    }
}

// 分程序处理
void sub_program() {
    if (!match(BEGIN_TOKEN)) {
        report_error("Syntax Error: Missing 'begin'",
                     current_token.line_number);
        return;
    }

    // 对于主程序，如果尚未设置上下文，则进行设置
    if (current_level == 0 && strcmp(current_proc, "main") == 0) {
        current_proc_var_start = var_count;
    }

    declaration_statement_list();
    execution_statement_list();
    // get_next_token() 已经跳过了 EOLN token，所以 current_token 应该是下一个真实的 token
    if (!match(END_TOKEN)) {
        // 错误位于当前意外 token 的位置
        report_error("Syntax Error: Missing 'end'", current_token.line_number);
    }

    // 如果这是主程序，将其添加到过程表
    // 计算变量范围：找到属于 main 的最后一个变量
    if (current_level == 0 && strcmp(current_proc, "main") == 0) {
        int main_var_end = current_proc_var_start - 1; // 默认：无变量
        // 找到属于 main 且在 0 层的最后一个变量
        for (int i = current_proc_var_start; i < var_count; i++) {
            if (strcmp(var_table[i].vproc, "main") == 0 &&
                var_table[i].vlev == 0) {
                main_var_end = i;
            }
        }
        add_procedure("main", INTEGER_TOKEN, current_proc_var_start,
                      main_var_end);
    }
}

// 程序入口处理
void program_() {
    sub_program();
    // sub_program 之后，我们不报告多余的字符，因为它由 sub_program 本身处理。
}

// 获取下一个Token
void get_next_token() {
    do {
        if (current_token_index < token_count) {
            current_token = tokens[current_token_index++];
        } else {
            strcpy(current_token.value, "EOF");
            current_token.type = EOF_TOKEN;
            current_token.line_number =
                (token_count > 0) ? tokens[token_count - 1].line_number + 1 : 1;
        }
    } while (current_token.type == EOLN_TOKEN &&
             current_token_index <= token_count);
}

// 将类型编号转换为类型名称字符串
const char* get_type_name(int type) {
    switch (type) {
    case INTEGER_TOKEN:
        return "integer";
    case FUNCTION_TOKEN:
        return "function";
    default:
        return "unknown";
    }
}

// 输出变量表到 .var 文件
void output_var_table(const char* filename) {
    FILE* f = fopen(filename, "w");
    if (!f) {
        perror("Error creating .var file");
        return;
    }

    for (int i = 0; i < var_count; i++) {
        fprintf(f, "%-16s %-16s %d %-16s %d %d\n", var_table[i].name,
                var_table[i].vproc, var_table[i].vkind,
                get_type_name(var_table[i].vtype), var_table[i].vlev,
                var_table[i].vadr);
    }

    fclose(f);
}

// 输出过程表到 .pro 文件
void output_pro_table(const char* filename) {
    FILE* f = fopen(filename, "w");
    if (!f) {
        perror("Error creating .pro file");
        return;
    }

    for (int i = 0; i < pro_count; i++) {
        fprintf(f, "%-16s %-16s %d %d %d\n", pro_table[i].name,
                get_type_name(pro_table[i].ptype), pro_table[i].plev,
                pro_table[i].fadr, pro_table[i].ladr);
    }

    fclose(f);
}

// 加载Token
void load_tokens(const char* dyd_filename) {
    FILE* dyd_file = fopen(dyd_filename, "r");
    if (!dyd_file) {
        perror("Error loading .dyd file");
        exit(1);
    }
    tokens = malloc(2000 * sizeof(Token));
    if (!tokens) {
        perror("Memory allocation error");
        exit(1);
    }
    int i = 0, line = 1;
    char val[100];
    int type;
    while (fscanf(dyd_file, "%s %d", val, &type) == 2) {
        strcpy(tokens[i].value, val);
        tokens[i].type = type;
        tokens[i].line_number = line;
        if (type == EOLN_TOKEN) {
            line++;
        }
        i++;
    }
    token_count = i;
    fclose(dyd_file);
}

// 主函数
int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("Usage: %s <basename>\n", argv[0]);
        return 1;
    }
    char dyd[256], err[256], var[256], pro[256];
    sprintf(dyd, "%s.dyd", argv[1]);
    sprintf(err, "%s.err", argv[1]);
    sprintf(var, "%s.var", argv[1]);
    sprintf(pro, "%s.pro", argv[1]);

    err_file = fopen(err, "w");
    if (!err_file) {
        perror("创建 .err 文件时出错");
        return 1;
    }
    load_tokens(dyd);
    if (token_count > 0) {
        get_next_token();
        program_();
        printf("分析完成\n");
    } else {
        printf("输入的Token文件为空。\n");
    }
    fclose(err_file);

    // 输出变量表和过程表
    output_var_table(var);
    output_pro_table(pro);

    FILE* check = fopen(err, "r");
    if (check) {
        fseek(check, 0, SEEK_END);
        if (ftell(check) == 0) {
            printf("未发现错误。\n");
            fclose(check);
            remove(err);
        } else {
            printf("发现错误。请检查 %s。\n", err);
            fclose(check);
        }
    }
    free(tokens);
    return has_error_reported ? 1 : 0;
}