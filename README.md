# Compiler Project

这是一个简单的编译器前端实现，包含词法分析器 (Lexer) 和语法分析器 (Parser)。
Code by `吴昊泽 2023080905020` for `编译原理大实验-张栗粽教授` 
## 实验说明（PDF）

实验说明文档：[实验说明.pdf](./实验说明.pdf)  

## 项目结构

- `lexer.c`: 词法分析器源码
- `parser.c`: 语法分析器源码
- `test*.txt`: 测试用例文件

## 编译说明

**注意：** 为兼容 Windows 环境，源码文件可能使用 GBK 编码。在编译前请确保编辑器或编译器设置正确，避免乱码。

使用 GCC 编译：

```bash
gcc lexer.c -o lexer.exe
gcc parser.c -o parser.exe
```

你也可以直接使用我编译好的exe进行测试

## 运行说明

### 1. 词法分析 (Lexer)

词法分析器读取源代码文件（如 `test.txt`），并生成 `.dyd` (Token流) 和 `.err` (错误信息) 文件。

**用法：**
```bash
lexer.exe <源代码文件名>
```

**示例：**
```bash
lexer.exe test.txt
```

### 2. 语法分析 (Parser)

语法分析器读取由词法分析器生成的 `.dyd` 文件，进行语法分析并生成变量表 (`.var`) 和过程表 (`.pro`)。

**重要提示：**
运行 `parser.exe` 时，参数应为**文件名（不带扩展名）**。程序会自动寻找对应的 `.dyd` 文件。

**用法：**
```bash
parser.exe <文件名(无扩展名)>
```

**正确示例：**
```bash
parser.exe test
```
*(程序将读取 `test.dyd`)*

**错误示例：**
```bash
parser.exe test.txt
```
*(这将导致程序尝试读取 `test.txt.dyd`，从而报错)*
