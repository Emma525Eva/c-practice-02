# shell note 13

### main.c 应该包含哪些部分

建议按照下面的顺序组织代码。

| 顺序 | 代码部分       | 主要功能                        |
| ---- | -------------- | ------------------------------- |
| 1    | 头文件和宏定义 | 引入系统 API、定义常量          |
| 2    | 数据结构       | Token、Command、Pipeline、Shell |
| 3    | 工具函数       | 内存管理、字符串处理            |
| 4    | Lexer          | 词法分析                        |
| 5    | Parser         | 语法解析                        |
| 6    | 内置命令       | cd、pwd、exit                   |
| 7    | 重定向         | `<`、`>`、`>>`                  |
| 8    | 普通命令执行   | fork、execvp                    |
| 9    | 管道执行       | pipe、dup2                      |
| 10   | 后台运行       | `&`、waitpid                    |
| 11   | 信号处理       | SIGINT、SIGCHLD                 |
| 12   | Shell 主循环   | 输入、解析、执行                |
| 13   | main           | 程序入口                        |

### 完整函数清单

下面是单文件版本需要实现的函数。

#### 1. 工具函数

```c
char *get_current_dir(void);

char *safe_strdup(const char *str);

int is_empty_line(const char *str);

void trim_whitespace(char *str);

void print_error(const char *message);
```

#### 2. 词法分析函数

```c
int is_operator(char c);

int lexer_tokenize(const char *input,Token **tokens,int *token_count);

void free_tokens(Token *tokens, int token_count);
```

#### 3. 语法解析函数

```c
int parse_tokens(Token *tokens,int token_count,Pipeline *pipeline);

int parse_command(Token *tokens,int start,int end,Command *command);

int validate_syntax(Token *tokens, int token_count);

void free_pipeline(Pipeline *pipeline);
```

#### 4. 内置命令

```c
int is_builtin(char *command);

int execute_builtin(Shell *shell, Command *command);

int builtin_cd(Shell *shell, char **argv);

int builtin_pwd(void);

int builtin_exit(Shell *shell);
```

#### 5. 重定向函数

```c
int apply_input_redirect(const char *filename);

int apply_output_redirect(const char *filename);

int apply_append_redirect(const char *filename);

int apply_redirection(Command *command);
```

#### 6. 命令执行函数

```c
int execute_command(Command *command);

int execute_external(Command *command);

int wait_for_process(pid_t pid);
```

#### 7. 管道函数

```c
int execute_pipeline(Pipeline *pipeline);

int create_pipes(int (*pipefd)[2], int count);

void close_all_pipes(int (*pipefd)[2], int count);

int execute_pipeline_child(Pipeline *pipeline,int index,int (*pipefd)[2]);
```

#### 8. 后台运行函数

```c
int execute_background(Pipeline *pipeline);

void check_background_jobs(void);

void add_job(pid_t pid);
```

这里如果想管理完整的后台管道，建议后面将整个 Pipeline 的进程 PID 统一记录，而不是只记录第一个子进程。

#### 9. 信号处理函数

```c
void init_signals(void);

void handle_sigint(int signo);

void handle_sigchld(int signo);
```

#### 10. Shell 主程序

```c
void init_shell(Shell *shell);

void print_prompt(Shell *shell);

void shell_loop(Shell *shell);

void cleanup_shell(Shell *shell);

int main(void);
```

### 数据结构也全部放在 main.c 顶部

建议使用下面四个结构体：

```c
typedef enum {
    TOKEN_WORD,
    TOKEN_PIPE,
    TOKEN_INPUT,
    TOKEN_OUTPUT,
    TOKEN_APPEND,
    TOKEN_BACKGROUND
} TokenType;

typedef struct {
    TokenType type;
    char *value;
} Token;

typedef struct {
    char **argv;
    int argc;

    char *input_file;
    char *output_file;

    int append;
} Command;

typedef struct {
    Command *commands;
    int command_count;

    int background;
} Pipeline;

typedef struct {
    char *current_dir;
    char *previous_dir;

    int running;
} Shell;
```

### 实际开发顺序

虽然所有代码都写在一个文件里，但仍然要分阶段完成。

| 阶段 | 完成内容 | 验收标准 |
|---|---|---|
| 1 | Shell 基础功能 | ls、cd、pwd、exit |
| 2 | Lexer | 正确识别命令和特殊符号 |
| 3 | Parser | 正确生成 Pipeline |
| 4 | 输入输出重定向 | `<`、`>`、`>>` |
| 5 | 管道 | 支持多级 `|` |
| 6 | 组合功能 | 管道两端重定向 |
| 7 | 后台运行 | 支持 `&` |
| 8 | 信号处理 | Ctrl+C 不退出 Shell |
| 9 | 美化界面 | 动态提示符 |
| 10 | 调试检测 | GDB、Valgrind |