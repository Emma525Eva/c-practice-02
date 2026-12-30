# shell note 12

> 目标是实现一个具有基本 Bash 功能的简易 Shell，支持：
>
> 1. 普通命令执行：`ls`、`pwd`、`mkdir`、`echo` 等。
> 2. 管道：`|`
> 3. 输入重定向：`<`
> 4. 输出重定向：`>`
> 5. 追加重定向：`>>`
> 6. 后台运行：`&`
> 7. 内置命令：`cd`、`exit`、`pwd` 等。
> 8. 信号处理：`Ctrl+C` 不退出 Shell。
> 9. 多级管道：`ls | grep txt | wc -l`
> 10. 管道两端重定向。
> 11. 支持 Shell 嵌套运行。
> 12. 内存管理、错误处理和调试。

**将 Shell 分为输入、词法解析、语法解析、命令执行、进程管理、资源管理六个部分。**

### 一、理解shell执行命令的原理

#### 1.普通命令的执行过程

例如：

```b
ls -l
```

Shell 大致执行以下过程：

```
1. 获取用户输入
ls -l

2. 解析命令
命令名：ls
参数：-l

3. fork()
创建子进程

4. execvp()
子进程执行 ls -l

5. waitpid()
父进程等待子进程结束

6. 返回 Shell
显示下一次命令提示符
```

重点掌握三个函数：

| 函数        | 作用                     |
| ----------- | ------------------------ |
| `fork()`    | 创建子进程               |
| `execvp()`  | 用新程序替换当前进程映像 |
| `waitpid()` | 等待指定子进程           |

注意：**`execvp()` 成功后不会返回原来的程序；只有执行失败时才会返回。**

#### 2. 管道的执行原理

例如：

```b
cat 1.txt | grep abc | wc -l
```

需要创建两个管道和三个子进程。

```
三个命令的连接关系
进程 1：cat 1.txt
标准输出 stdout

管道 1：pipe()

进程 2：grep abc
标准输入 stdin 接收管道 1
标准输出 stdout 写入管道 2

管道 2：pipe()

进程 3：wc -l
标准输入 stdin
```

主要使用：

```c
pipe();
fork();
dup2();
close();
execvp();
waitpid();
```

其中：

- `pipe()`：创建管道。
- `dup2()`：将管道文件描述符复制到标准输入或标准输出。
- `close()`：关闭不再需要的文件描述符。

**注意：**`mkfifo()` **不需要作为本项目的必需功能。**

`pipe()` 创建的是匿名管道，主要用于相关进程之间通信；`mkfifo()` 创建的是有名字的 FIFO，可以供不同进程通过文件系统中的路径进行通信。本次 `|` 使用 `pipe()` 就可以完成。

#### 3. 三个 TASK 命令的执行结果

这里有一个容易忽略的问题：三个命令是有先后顺序的，后面的命令会修改前面的文件。

假设初始 `1.txt` 有一些名字。

第一个命令：

```
cat 1.txt | awk '{print $1}' | sort | uniq -c | sort -r -n | head -n 5
```

作用：

- 读取 `1.txt`。
- 提取每行第一个字段。
- 排序。
- 统计每个名字出现次数。
- 按次数从大到小排序。
- 输出前五名。

具体结果取决于 `1.txt` 的内容，不能在没有文件内容的情况下确定具体名字和次数。

第二个命令：

```
grep "rzj" > 2.txt < 1.txt
```

作用是从 `1.txt` 中读取数据，筛选包含 `rzj` 的行，然后写入 `2.txt`。

这里尤其需要理解：输入重定向和输出重定向可以同时出现。

第三个命令：

```
echo "the answer is 42" > 1.txt
```

会将 `1.txt` 原来的内容清空，然后写入：

```
the answer is 42
```

因此，如果按照顺序执行，第三个命令执行之后，原来的 `1.txt` 内容就被覆盖了。

### 二、C代码应该分成哪些模块

## **1. 项目目录结构**

```
xxx-super-shell/
│
├── Makefile
│
├── include/
│   ├── shell.h
│   ├── parser.h
│   ├── executor.h
│   ├── builtin.h
│   ├── redirect.h
│   ├── signal.h
│   └── utils.h
│
├── src/
│   ├── main.c
│   ├── shell.c
│   ├── parser.c
│   ├── lexer.c
│   ├── executor.c
│   ├── pipeline.c
│   ├── redirect.c
│   ├── builtin.c
│   ├── signal.c
│   └── utils.c
│
├── test/
│   ├── test_pipe.sh
│   ├── test_redirect.sh
│   ├── test_builtin.sh
│   └── test_background.sh
│
└── README.md
```

每个文件负责不同的功能。

| 文件         | 主要职责                     |
| ------------ | ---------------------------- |
| `main.c`     | 程序入口                     |
| `shell.c`    | Shell 主循环、提示符         |
| `lexer.c`    | 识别命令、参数、特殊符号     |
| `parser.c`   | 将 Token 组织成命令结构      |
| `executor.c` | 执行普通命令                 |
| `pipeline.c` | 执行多级管道                 |
| `redirect.c` | 输入输出重定向               |
| `builtin.c`  | 实现内置命令                 |
| `signal.c`   | 信号处理                     |
| `utils.c`    | 内存管理、错误处理等辅助函数 |

为什么需要同时有 `lexer.c` 和 `parser.c`？

因为它们解决的是两个不同的问题：

- Lexer：识别输入字符串中的单词和特殊符号。
- Parser：根据特殊符号之间的关系，组织成可以执行的命令结构。

例如：

```b
cat < 1.txt | grep abc | wc -l > 2.txt
```

Lexer 负责识别：

```
WORD(cat)
REDIRECT_IN(<)
WORD(1.txt)
PIPE(|)
WORD(grep)
WORD(abc)
PIPE(|)
WORD(wc)
WORD(-l)
REDIRECT_OUT(>)
WORD(2.txt)
```

Parser 负责将这些 Token 组织成三个命令，并记录输入、输出重定向。

### 三、需要设计哪些数据结构

#### 1. Token：词法单元

文件：`parser.h`

```c
typedef enum {
    TOKEN_WORD,
    TOKEN_PIPE,         // |
    TOKEN_INPUT,        // <
    TOKEN_OUTPUT,       // >
    TOKEN_APPEND,       // >>
    TOKEN_BACKGROUND   // &
} TokenType;           //TokenType是枚举类型(enum)

typedef struct {
    TokenType type;
    char *value;
} Token;
```

> 枚举（ enum ）是一种用户自定义的整数类型，用来把一组相关的整数常量起成名字，提高可读性。
>
> 对应图里：
>
> ```c
> typedef enum {
>     TOKEN_WORD,
>     TOKEN_PIPE,
>     TOKEN_INPUT,
>     TOKEN_OUTPUT,
>     TOKEN_APPEND,
>     TOKEN_BACKGROUND
> } TokenType;
> ```
>
> 本质上就是：
>
> TOKEN_WORD 默认 = 0 
>
> TOKEN_PIPE = 1 
>
> TOKEN_INPUT = 2 
>
> TOKEN_OUTPUT = 3 
>
> TOKEN_APPEND = 4 
>
> TOKEN_BACKGROUND = 5
>
> 也可以手动指定：
>
> ```c
> typedef enum {
>     TOKEN_WORD = 1,
>     TOKEN_PIPE,   // 自动 = 2
>     TOKEN_INPUT   // 自动 = 3
> } TokenType;
> ```
>
> 所以：
>
> ```c
> TokenType t = TOKEN_PIPE;
> ```
>
> 意思就是  t 里存的是整数  1 ，但写  TOKEN_PIPE 比写  1 清楚。
>
> 在这个shell 里，一个 token 用结构体保存：
>
> ```c
> typedef struct {
>     TokenType type;   // 是哪种符号：单词/管道/重定向...
>     char *value;      // 具体文本，比如 "ls"、"|"
> } Token;
> ```
>
> 比如输入` |` ：
>
> ```c
> type = TOKEN_PIPE;  // 底层是整数 1
> value = "|";
> ```
>
> 为什么不用数字：
>
>  if (type == 1)  不知道 1 是什么
>
>  if (type == TOKEN_PIPE) 一眼看懂
>
> 一句话：枚举就是给一组整数状态命名，方便程序判断类型，不是结构体，也不存字符串。

例如：

```b
cat < 1.txt | grep abc
```

可以解析为：

| Token类型   | value |
| ----------- | ----- |
| TOKEN_WORD  | cat   |
| TOKEN_INPUT | <     |
| TOKEN_WORD  | 1.txt |
| TOKEN_PIPE  | \|    |
| TOKEN_WORD  | grep  |
| TOKEN_WORD  | abc   |

实际实现时，特殊符号的 `value` 可以保存符号本身，也可以设为 `NULL`，只通过 `type` 判断。

#### 2. Command：单条命令

```c
typedef struct {
    char **argv;
    int argc;

    char *input_file;
    char *output_file;

    int append;
} Command;
```

解释：

| 成员          | 作用             |
| ------------- | ---------------- |
| `argv`        | 命令及参数       |
| `argc`        | 参数数量         |
| `input_file`  | 输入文件         |
| `output_file` | 输出文件         |
| `append`      | 是否使用追加模式 |

例如：

```b
grep -n abc < 1.txt > 2.txt
```

解析得到：

```
argv[0] = "grep"
argv[1] = "-n"
argv[2] = "abc"

input_file = "1.txt"
output_file = "2.txt"
append = 0
```

如果使用：

```b
ls >> 1.txt
```

则：

```
append = 1
```

## **3. Pipeline：管道结构**

```c
typedef struct {
    Command *commands;
    int command_count;

    int background;
} Pipeline;
```

解释：

- `Command *commands`：指向一个`Command`结构体数组，数组内的每个元素代表管道中的一条命令。
- `int command_count`：数组中有多少条命令，也就是管道分成了几段。
- `int background`：是否要求在后台执行，对应命令末尾的`&`。通常用`1`表示后台，`0`表示前台。

例如：

```b
cat 1.txt | grep abc | wc -l
```

最终得到：

```
commands[0]:cat 1.txt
commands[1]:grep abc
commands[2]:wc -l

command_count=3
```

如果最后存在 `&`：

```b
sleep 100 &
```

则：

```
background = 1;
```

#### 4. Shell：Shell 全局状态

文件：`shell.h`

```c
typedef struct {
    char *current_dir;
    char *previous_dir;

    int running;
} Shell;
```

这里保存 Shell 的运行状态。

解释：

- `char *current_dir`：保存shell当前所在目录，也就是当前工作路径字符串。
- `char *previous_dir`：保存上一次所在目录，主要用于实现`cd -`，即返回之前的目录。
- `int running`：控制shell主循环是否继续进行。通常`1`表示运行，`0`表示退出。

后续还可以加入：

- 最近一次命令的退出状态。
- 前台进程组 ID。
- 后台任务列表。
- 作业编号。

### 四、所有需要编写的函数清单

#### 模块一：Shell 主程序

文件：`main.c`、`shell.c`

| 函数              | 作用            |
| ----------------- | --------------- |
| `main()`          | 程序入口        |
| `init_shell()`    | 初始化 Shell    |
| `shell_loop()`    | Shell 主循环    |
| `print_prompt()`  | 显示命令提示符  |
| `read_command()`  | 读取用户输入    |
| `cleanup_shell()` | 释放 Shell 资源 |

主循环的基本逻辑：

```c
void shell_loop(Shell *shell)
{
    while (shell->running) {

        print_prompt(shell);

        char *line = read_command();

        if (line == NULL)
            break;

        // 词法分析
        // 语法解析
        // 执行命令
        // 释放资源
    }
}
```

这里有一个重要原则：

**Shell 主进程不能因为执行外部命令而被替换掉。**

所以不能直接在主 Shell 进程中调用 `execvp()` 执行普通外部命令。

应该通过 `fork()` 创建子进程，再让子进程调用 `execvp()`。

#### 模块二：词法分析 Lexer

文件：`lexer.c`

| 函数                 | 作用                      |
| -------------------- | ------------------------- |
| `lexer_init()`       | 初始化词法分析器          |
| `lexer_next_token()` | 获取下一个 Token          |
| `lexer_tokenize()`   | 将字符串解析成 Token 数组 |
| `is_operator()`      | 判断是否为特殊符号        |
| `handle_quotes()`    | 处理单引号和双引号        |
| `free_tokens()`      | 释放 Token 数组           |

例如：

```b
echo "hello world"
```

不能简单使用：

```c
strtok(input, " ");
```

因为这样会把：

```
"hello world"
```

错误地拆成两个参数。

正确结果应该是：

```
argv[0] = "echo"
argv[1] = "hello world"
```

另外，Lexer 必须能够区分：

```b
>
```

和：

```b
>>
```

不能把 `>>` 错误地拆成两个 `>`。

建议使用状态变量：

```c
typedef enum {
    NORMAL,
    SINGLE_QUOTE,
    DOUBLE_QUOTE
} ParseState;
```

在 NORMAL 状态识别特殊符号，在引号状态中将相应字符作为普通内容处理。

为了接近 Bash，还需要考虑转义字符、引号不匹配等情况。不过第一版可以先完成单引号、双引号和基本空格处理。

#### 模块三：语法解析 Parser

文件：`parser.c`

| 函数                  | 作用             |
| --------------------- | ---------------- |
| `parse_tokens()`      | 解析 Token 数组  |
| `parse_pipeline()`    | 解析多级管道     |
| `parse_command()`     | 解析单条命令     |
| `parse_redirection()` | 解析重定向       |
| `parse_background()`  | 解析后台运行符号 |
| `validate_syntax()`   | 检查语法是否合法 |
| `free_pipeline()`     | 释放 Pipeline    |

例如：

```b
cat < 1.txt | grep abc | wc -l > 2.txt &
```

Parser 应当得到：

```
Pipeline
│
├── background = 1
│
├── Command 0
│   ├── argv: cat
│   └── input_file: 1.txt
│
├── Command 1
│   ├── argv: grep abc
│   └── 无重定向
│
└── Command 2
    ├── argv: wc -l
    └── output_file: 2.txt
```

第一版 Parser 可以明确限制：

- 输入重定向只能出现在整个管道的最左侧命令。
- 输出重定向只能出现在整个管道的最右侧命令。
- 不支持中间命令单独重定向。
- 不支持多个输入或输出重定向。

这样能减少很多复杂度。

#### 模块四：普通命令执行

文件：`executor.c`

| 函数                 | 作用             |
| -------------------- | ---------------- |
| `execute_command()`  | 执行普通命令     |
| `execute_external()` | 执行外部程序     |
| `execute_builtin()`  | 执行内置命令     |
| `fork_and_execute()` | 创建子进程并执行 |
| `wait_for_process()` | 等待子进程结束   |

执行外部命令的核心代码：

```c
pid_t pid = fork();

if (pid == 0) {

    execvp(argv[0], argv);

    perror("execvp");
    _exit(127);

}
else if (pid > 0) {

    waitpid(pid, NULL, 0);

}
else {

    perror("fork");

}
```

注意：如果子进程执行 `execvp()` 失败，应该使用 `_exit()` 退出，避免执行父进程中不必要的清理逻辑。

解释：

- `pid_t pid=fork()`:调用`fork()`创建一个子进程。调用成功后会返回两次：在父进程中返回子进程PID，大于0；在子进程中返回`0`；创建失败返回`-1`。

- 子进程：执行命令 

  ```c
  if(pid==0){
   execvp(argv[0],argv);
   perror("execvp");
   _exit(127);
  }
  ```

  `pid==0`表示当前是子进程；

  `execvp(argv[0],argv)`用外部程序替换当前子进程；

  `execvp`会在`argv[0]`不含`/`时，根据`PATH`查找程序，例如把`ls`找到`/user/bin/ls`；

  如果执行成功，`execvp`不会返回，后面的代码不会执行；

  如果返回，说明执行失败，例如命令不存在；

  `_exit(127)`让子进程以状态码127退出，表示“命令未找到或无法执行”；

  这里使用`_exit`，而不是普通`exit`，因为子进程复制了父进程状态，调用`exit`会刷新标准I/O缓冲区，可能造成输出重复，`_exit`直接结束当前进程。

- 父进程：等待子进程

  ```c
  else if(pid>0){
   waitpid(pid,NULL,0);
  }
  ```

  `pid>0`表示当前是父进程；

  `waitpid(pid,NULL,0)`表示刚才创建的那个子进程结束；

  `NULL`表示暂时不保存退出状态；

  最后一个参数`0`不是阻塞等待，直到子进程结束。


  #### 模块五：输入输出重定向

文件：`redirect.c`

| 函数                      | 作用             |
| ------------------------- | ---------------- |
| `apply_input_redirect()`  | 实现 `<`         |
| `apply_output_redirect()` | 实现 `>`         |
| `apply_append_redirect()` | 实现 `>>`        |
| `apply_redirection()`     | 统一处理重定向   |
| `restore_stdio()`         | 恢复标准输入输出 |

这部分主要使用：

```c
open();
close();
dup();
dup2();
```

**输入重定向** `<`

例如：

```b
cat < 1.txt
```

核心实现：

```
int fd = open("1.txt", O_RDONLY);

if (fd < 0) {
    perror("open");
    return -1;
}

if (dup2(fd, STDIN_FILENO) < 0) {
    perror("dup2");
    close(fd);
    return -1;
}

close(fd);
```

解释：

```c
int fd=open("1.txt",O_RDONLY);
```

- `open`：系统调用；
- `1.txt`：要作为输入源的文件；
- `O_RDONLY`：只读打开；
- `fd`：新分配的文件描述符，比如是`3`；
- `fd<0`：打开失败，返回`-1`，设置`errno`；

```c
if(dup2(fd,STDIN_FILENO)<0){
 perror("dup2");
 close(fd);
 return -1;
}
```

- `STDIN_FILENO`：就是`0`（标准输入）；
- `dup2(fd,0)`：如果`0`原本指向终端，先关闭原来的`0`，再让文件描述符`0`指向`1.txt`；
- `dup2`成功后：`0`->1.txt  `3`->1.txt
- 返回值：成功返回新描述符（这里就是`0`），失败返回`-1`。

它相当于将：

```
标准输入 0
```

替换为：

```
文件 1.txt
```

**输出重定向** `>`

例如：

```b
echo hello > 1.txt
```

核心实现：

```c
int fd = open("1.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
```

然后：

```c
dup2(fd, STDOUT_FILENO);
close(fd);
```

解释：

- `O_WRONLY`：只写；
- `O_CREAT`：文件不存在就创建；
- `O_TRUNC`：文件已经存在就直接清空内容，长度变0；
- `0644`：新建文件权限，`6` 所有者读写，`4` 同组只读，`4` 其他人只读；
- `STDOUT_FILENO`：就是`1`（标准输出）。

**追加重定向** `>>`

例如：

```b
echo hello >> 1.txt
```

核心实现：

```c
int fd = open("1.txt",O_WRONLY | O_CREAT | O_APPEND,0644);
```

解释：

- `O_APPEND`:追加模式。

区别在于：

| 运算符 | 打开文件的标志 | 作用 |
| ------ | -------------- | ---- |
| `>`    | `O_TRUNC`      | 覆盖 |
| `>>`   | `O_APPEND`     | 追加 |
| `<`    | `O_RDONLY`     | 读取 |

**特别注意：重定向和管道的组合必须有明确的优先级。**

例如：

```b
cat < 1.txt | grep abc | wc -l > 2.txt
```

第一个进程：

```
stdin = 1.txt
stdout = 管道1写端
```

第二个进程：

```
stdin = 管道1读端
stdout = 管道2写端
```

第三个进程：

```
stdin = 管道2读端
stdout = 2.txt
```

因此，每个子进程需要按照以下顺序设置文件描述符：

1. 设置管道输入输出。
2. 设置该命令允许的文件重定向。
3. 关闭不再需要的文件描述符。
4. 调用 `execvp()`。

#### 模块六：多级管道

文件：`pipeline.c`

| 函数                       | 作用                   |
| -------------------------- | ---------------------- |
| `execute_pipeline()`       | 执行整条管道           |
| `create_pipes()`           | 创建管道               |
| `execute_pipeline_child()` | 执行管道中的一个子命令 |
| `connect_pipe()`           | 连接管道输入输出       |
| `close_all_pipes()`        | 关闭所有管道文件描述符 |
| `wait_pipeline()`          | 等待所有管道子进程     |

例如：

```b
cat 1.txt | grep abc | wc -l
```

需要：

```c
int pipefd[2][2];
```

两个管道，每个管道有两个文件描述符。

- `pipefd[i][0]`：读端。
- `pipefd[i][1]`：写端。

对于 N 个命令，需要 N-1 个管道。

推荐执行算法：

```
1. 根据命令数量创建 N-1 个管道

2. 循环创建 N 个子进程

3. 对于第 i 个子进程：
   如果 i > 0：
       将前一个管道的读端连接到 stdin

   如果 i < N-1：
       将当前管道的写端连接到 stdout

   如果是第一个命令：
       处理输入重定向

   如果是最后一个命令：
       处理输出重定向

   关闭所有不需要的管道描述符

   execvp() 执行命令

4. 父进程关闭所有管道描述符

5. 等待所有子进程结束
```

这里有一个非常重要的细节：

**父进程和子进程都必须正确关闭管道文件描述符。**

否则可能出现：

```b
cat 1.txt | grep abc
```

命令一直不结束的问题。

原因是某些进程仍然持有管道写端，导致读取端一直无法收到 EOF。

#### 模块七：内置命令

文件：`builtin.c`

建议至少实现以下函数：

| 函数                | 作用               |
| ------------------- | ------------------ |
| `is_builtin()`      | 判断是否为内置命令 |
| `execute_builtin()` | 分发内置命令       |
| `builtin_cd()`      | 切换目录           |
| `builtin_pwd()`     | 获取当前目录       |
| `builtin_exit()`    | 退出 Shell         |
| `builtin_echo()`    | 输出文本           |
| `builtin_export()`  | 设置环境变量       |
| `builtin_unset()`   | 删除环境变量       |

#### 模块八：后台运行

文件：`executor.c`、`pipeline.c`

需要实现：

| 函数                      | 作用               |
| ------------------------- | ------------------ |
| `execute_background()`    | 执行后台命令       |
| `add_job()`               | 添加后台任务       |
| `remove_job()`            | 删除已结束任务     |
| `check_background_jobs()` | 检查后台进程状态   |
| `handle_sigchld()`        | 处理子进程结束信号 |

例如：

```b
sleep 100 &
```

正常执行：

```
Shell
  |
  fork()
  |
子进程执行 sleep 100
  |
父进程不等待
  |
立即返回命令提示符
```

这里需要区分：

```c
waitpid(pid, &status, 0);
```

和：

```c
waitpid(pid, &status, WNOHANG);
```

区别：

- `0`：阻塞等待。
- `WNOHANG`：不阻塞，子进程还没结束就立即返回。

后台运行时，不能让 Shell 一直等待后台进程。

同时要注意，后台运行的不只是普通命令，也可以是一整条管道：

```b
cat 1.txt | grep abc | wc -l &
```

这种情况下应该把整条 Pipeline 当作一个后台作业管理。

#### 模块九：信号处理

文件：`signal.c`

需要实现：

| 函数                      | 作用                   |
| ------------------------- | ---------------------- |
| `init_signals()`          | 初始化信号处理         |
| `handle_sigint()`         | 处理 SIGINT            |
| `handle_sigchld()`        | 处理 SIGCHLD           |
| `restore_child_signals()` | 恢复子进程信号默认行为 |

主要使用：

```c
sigaction();
sigemptyset();
sigaddset();
sigprocmask();
```

需要认识的信号：

| 信号      | 作用               |
| --------- | ------------------ |
| `SIGINT`  | Ctrl+C             |
| `SIGTERM` | 终止进程           |
| `SIGCHLD` | 子进程状态发生变化 |
| `SIGTSTP` | Ctrl+Z             |

**Ctrl+C 应该如何处理？**

要求：

```
Ctrl+C 不能终止 Shell
```

但是有一个重要区别：

**不能终止 Shell，不代表不能终止正在运行的命令。**

例如：

```
sleep 100
```

当用户按下 Ctrl+C：

- Shell 应该继续运行。
- 前台的 `sleep` 应该能够被中断。

因此：

| 进程           | SIGINT 处理                      |
| -------------- | -------------------------------- |
| Shell 父进程   | 忽略 SIGINT 或采用适当的处理方式 |
| 普通前台子进程 | 恢复 SIGINT 默认行为             |
| 后台子进程     | 按后台任务策略处理               |

特别提醒：如果 Shell 只是忽略 SIGINT，而没有给子进程恢复默认信号处理，子进程可能也会忽略 Ctrl+C。

**SIGCHLD 的作用**

例如：

```b
sleep 5 &
```

五秒后，子进程结束。操作系统向父进程发送 `SIGCHLD`。

Shell 可以通过：

```c
waitpid(-1, &status, WNOHANG);
```

回收已经结束的子进程，避免产生僵尸进程。

注意：信号处理函数中不要直接执行 `printf()`、`malloc()` 等不适合在异步信号处理环境中调用的操作。更稳妥的做法是设置一个 `volatile sig_atomic_t` 标志，由 Shell 主循环负责回收子进程。

#### 模块十：辅助函数和内存管理

文件：`utils.c`

| 函数                | 作用             |
| ------------------- | ---------------- |
| `get_current_dir()` | 获取当前工作目录 |
| `safe_malloc()`     | 安全分配内存     |
| `safe_realloc()`    | 安全重新分配内存 |
| `safe_strdup()`     | 复制字符串       |
| `free_command()`    | 释放 Command     |
| `free_pipeline()`   | 释放 Pipeline    |
| `print_error()`     | 统一输出错误     |
| `is_empty_line()`   | 判断空命令       |
| `trim_whitespace()` | 去除多余空白     |

建议规定：

- Lexer 负责分配 Token 字符串，`free_tokens()` 负责释放。
- Parser 负责分配 Command 和 Pipeline，`free_pipeline()` 负责释放。
- 执行器只读取解析结果，不擅自释放 Parser 拥有的内存。
- 主循环在执行完成后统一释放 Pipeline 和 Token。

这样可以减少重复释放、内存泄漏和悬空指针。
