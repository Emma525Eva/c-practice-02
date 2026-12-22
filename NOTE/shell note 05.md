# shell note 05

## 命令行解析

### 1.`strtok()`——字符串分割函数

**函数原型：**

```c
char *strtok(char *str,const char *delim);
```

参数：

- `str`:需要分割的字符串；
- `delim`:分隔符。

返回值：

- 返回拆分出来的字符串。；
- 没有更多内容时返回NULL。

例如：

```c
#include <stdio.h>
#include <string.h>
int main(void)
{
    char command[] = "ls -l /home";
    char *token = strtok(command, " ");
    while (token != NULL)
    {
        printf("%s\n", token);
        token = strtok(NULL, " ");
    }
    return 0;
}
```

输出：

```
ls
-l
/home
```

**但是 strtok() 有一个重要问题！**

```bash
echo "hello world"
```

如果直接使用：

```c
strtok(command, " ");
```

结果是：

```
echo
"hello
world"
```

但希望得到：

```
echo
hello world
```

也就是说：**引号内部的空格不能被当作参数分隔符。**

### 2.`execvp()`如何使用 `argv`

函数原型：

```c
int execvp(const char *file, char *const argv[]);
```

例如：

```c
char *args[] = {
    "ls",
    "-l",
    "/home",
    NULL
};
execvp(args[0], args);
```

这里：

```c
args[0]
```

表示执行的程序名称。

```c
args
```

表示传递给程序的参数数组。

注意最后必须使用：

```c
NULL
```

作为参数数组的结束标记。

### 3.空格处理

#### 1.连续空格

例如：

```bash
ls       -l       /home
```

连续空格通常应该被视为一个分隔区域。

解析结果仍然是：

```
ls
-l
/home
```

#### 2. 前后空格

例如：

```bash
    ls -l    
```

开头和结尾的空格不应该产生空参数。

#### 3. Tab 制表符

例如：

```bash
ls	-l
```

Tab 通常也可以作为单词分隔符。

因此，解析时通常要考虑：

```
' '
'\t'
'\n'
```

常用函数：

```c
isspace()
```

函数原型：

```c
int isspace(int c);
```

它可以判断字符是否为空白字符。

需要包含：

```c
#include <ctype.h>
```

例如：

```c
if (isspace((unsigned char)c))
{
    // 当前字符是空白字符
}
```

### 4.引号处理

Shell 中主要需要理解两种引号：

1. 单引号 `'`
2. 双引号 `"`

#### 1. 双引号

例如：

```bash
echo "hello world"
```

双引号内部的空格不会分割参数。

结果：

```
echo
hello world
```

但是双引号内部仍然允许某些特殊功能，例如变量展开。

例如：

```bash
echo "hello $USER"
```

Shell 会尝试展开 `$USER` 变量。

#### 2. 单引号

例如：

```bash
echo 'hello world'
```

结果：

```
hello world
```

单引号内部的内容通常作为字面文本处理。

例如：

```bash
echo '$USER'
```

输出：

```
$USER
```

不会展开变量。

#### 3. 双引号和单引号的区别

| 输入            | 作用                     |
| --------------- | ------------------------ |
| `"hello world"` | 保留空格，允许变量展开   |
| `'hello world'` | 保留空格，不进行变量展开 |
| `hello world`   | 分割成两个参数           |

#### 4. 反斜杠转义

例如：

```bash
echo hello\ world
```

这里的反斜杠 `\` 表示转义。

它让后面的空格失去分隔作用。

最终参数：

```
hello world
```

还需要了解：

```bash
echo \"hello\"
```

反斜杠可以让双引号作为普通字符。

### 5.特殊符号识别

#### 1. 常见特殊符号

| 符号 | 含义             | 示例                |
| ---- | ---------------- | ------------------- |
| `|`  | 管道             | `ls \| grep text`   |
| `>`  | 输出重定向       | `echo hi > a.txt`   |
| `>>` | 追加重定向       | `echo hi >> a.txt`  |
| `<`  | 输入重定向       | `cat < a.txt`       |
| `2>` | 标准错误重定向   | `cmd 2> error.txt`  |
| `&`  | 后台执行         | `sleep 10 &`        |
| `;`  | 顺序执行         | `ls ; pwd`          |
| `&&` | 前一条成功后执行 | `make && ./app`     |
| `||` | 前一条失败后执行 | `make || echo fail` |

注意：`2>` 实际上由文件描述符数字 `2` 和重定向符号 `>` 组成。

#### 2. 为什么特殊符号不能简单地按照空格分割？

例如：

```bash
ls -l|grep txt
```

这里没有空格。但是 Shell 仍然必须识别出：

```
ls
-l
|
grep
txt
```

再例如：

```bash
echo hello>output.txt
```

也必须正确解析为：

```
echo
hello
>
output.txt
```

所以不能只依靠空格进行字符串分割。

### 6.Lexer（词法分析）

**Lexer：词法分析器。**

它的任务是：**把一串字符识别成一个个有意义的词法单元（Token）**。

可以定义 Token 类型：

```c
typedef enum
{
    TOKEN_WORD,
    TOKEN_PIPE,
    TOKEN_REDIRECT_OUT,
    TOKEN_REDIRECT_APPEND,
    TOKEN_REDIRECT_IN,
    TOKEN_SEMICOLON
} TokenType;
```

这里：

```c
typedef enum
```

定义一个枚举类型。

例如：

```c
TOKEN_WORD
```

代表普通单词。

```
TOKEN_PIPE
```

代表管道符号。

```
TOKEN_REDIRECT_OUT
```

代表输出重定向。

然后定义 Token 结构体：

```c
typedef struct
{
    TokenType type;
    char *value;
} Token;
```

例如输入：

```bash
echo hello > a.txt
```

可以得到：

| Token 类型         | value |
| ------------------ | ----- |
| TOKEN_WORD         | echo  |
| TOKEN_WORD         | hello |
| TOKEN_REDIRECT_OUT | >     |
| TOKEN_WORD         | a.txt |

注意：实际实现中还需要处理引号移除、转义、内存分配和错误检查。

**Lexer 的基本工作过程**

可以将 Lexer 理解为一个从左到右扫描字符的程序。

例如：

```bash
echo "hello world"
```

它需要：

1. 读取 `e`。
2. 继续读取 `c`、`h`、`o`。
3. 遇到空格，结束第一个 WORD。
4. 遇到双引号，进入双引号状态。
5. 读取 `hello world`，但不把中间空格当作分隔符。
6. 遇到结束双引号，退出双引号状态。
7. 结束解析。

实现时通常会用到一个状态变量：

```c
int in_single_quote = 0;
int in_double_quote = 0;
```

分别表示：

- 当前是否处于单引号内部。
- 当前是否处于双引号内部。

更完整的 Lexer 还需要识别反斜杠转义。

### 7.Parser（语法分析）

**Parser 负责理解 Token 之间的结构和关系。**

例如：

```bash
ls -l | grep txt
```

Lexer 得到：

```
WORD(ls)
WORD(-l)
PIPE
WORD(grep)
WORD(txt)
```

Parser 需要理解：

```
第一条命令：ls -l

管道：

第二条命令：grep txt
```

#### 1. Parser 为什么需要语法规则？

因为 Shell 不能随意组合 Token。

例如：

```bash
ls | grep txt
```

是合理的。但是：

```bash
| ls
```

通常是语法错误，因为管道前面没有命令。

所以 Parser 不只是分割字符串，还需要检查命令结构是否合理。

#### 2. 简单的 Shell 语法

```
command    = WORD+
pipeline   = command ("|" command)*
redirect   = ">" WORD | ">>" WORD | "<" WORD
```

这里的意思：

- `command`：一个或多个普通单词。
- `pipeline`：一条命令，或者多条由管道连接的命令。
- `redirect`：输入或输出重定向。

这只是学习用的简化规则，并不是完整 POSIX Shell 语法。

### 8.Lexer 和 Parser 的区别

| 对比     | Lexer            | Parser         |
| -------- | ---------------- | -------------- |
| 中文名称 | 词法分析         | 语法分析       |
| 主要任务 | 识别 Token       | 组织 Token     |
| 输入     | 字符串           | Token 序列     |
| 输出     | Token 序列       | 命令结构       |
| 关注点   | 字符、单词、符号 | 命令之间的关系 |