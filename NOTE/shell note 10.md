# shell note 10

### 1. fork()：创建子进程

函数原型：

```c
#include <unistd.h>
pid_t fork(void);
```

`fork()` 的作用是：**创建一个新的进程，这个新进程叫作子进程，原来的进程叫作父进程。**

例如：

```c
pid_t pid = fork();
```

执行这行代码后，会产生两个进程：

**原来的进程**

`Shell `父进程

**父进程**                                              **子进程**

`fork()`返回子进程 PID                     `fork()` 返回 0

最重要的是：`fork()` 在父子两个进程中都会返回，但是返回值不同。

| 返回值  | 含义                   |
| ------- | ---------------------- |
| 大于 0  | 父进程，返回子进程 PID |
| 等于 0  | 子进程                 |
| 等于 -1 | 创建失败               |

所以可以这样区分：

```c
pid_t pid = fork();

if (pid < 0)
{
    perror("fork");
}
else if (pid == 0)
{
    printf("我是子进程\n");
}
else
{
    printf("我是父进程\n");
}
```

注意：**父进程和子进程从 `fork()` 返回的位置继续执行，因此这两个分支会分别被执行。**

### 2. execvp()：执行外部命令

函数原型：

```c
#include <unistd.h>
int execvp(const char *file, char *const argv[]);
```

它的作用是：**用一个新的程序替换当前进程正在执行的程序。**

例如：

```c
char *argv[] = {
    "ls",
    "-l",
    NULL
};

execvp("ls", argv);
```

这就相当于执行：

```
ls -l
```

这里需要理解两个参数。

第一个参数：

```c
"ls"
```

表示要执行的程序名称。

第二个参数：

```c
argv
```

表示传递给程序的参数数组。

注意最后一个元素必须是：

```c
NULL
```

**因为 `execvp()` 需要通过它判断参数数组结束的位置**。

另外，`execvp()` 中的 `p` 表示它会根据环境变量 `PATH` 搜索可执行程序。

例如系统中的：

```
/usr/bin/ls
```

即使你传入：

```
execvp("ls", argv);
```

也可以找到并执行它。

**一个非常重要的特点：**

**如果 `execvp()` 执行成功，它不会返回！**

因为当前进程已经被新程序替换。

只有执行失败时，才会返回 `-1`。

所以通常这样写：

```c
execvp(argv[0], argv);
perror("execvp");
_exit(127);
```

这里的 `_exit(127)` 是为了避免执行失败后，子进程继续执行原来的 Shell 代码。

### 3. waitpid()：等待子进程结束

函数原型：

```c
#include <sys/types.h>
#include <sys/wait.h>
pid_t waitpid(pid_t pid, int *status, int options);
```

它的作用是：**让父进程等待指定的子进程结束或发生状态变化。**

例如：

```c
waitpid(pid, NULL, 0);
```

参数解释：

| 参数      | 含义               |
| --------- | ------------------ |
| `pid`     | 要等待的子进程 PID |
| `status`  | 保存子进程退出状态 |
| `options` | 等待选项           |

这里的：

```c
NULL
```

表示暂时不关心子进程的退出状态。

```c
0
```

表示阻塞等待。

也就是说，父进程会一直等到指定子进程结束。

为什么需要等待？

**因为如果父进程不回收已经结束的子进程，就可能产生僵尸进程（**Zombie Process）。

### 4.strtok()

**函数原型：**

```c
#include <string.h>
char *strtok(char *str,const char *delim);
```

参数：

- `str`:第一次调用时传入待切分的字符串；继续切同一串时传`NULL`；
- `delim`：分隔符集合，例如`", "`表示逗号和空格都可以作为分隔符。

返回值：

- 返回当前`token`的首地址；
- 没有更多`token`时返回`NULL`。

**调用规则**：

1. 第一次调用：`strtok(s,delim)`，开始切分`s`；
2. 后续调用：`strtok(NULL,delim)`，从上次停下的位置继续；
3. 每次可以更换`delim`；
4. 全部取完后返回`NULL`。

**工作过程**：

- 跳过开头属于`delim`的字符；
- 找到`token`起点后，继续寻找分隔符；
- 找到分隔符时，会把它改成`\0`，从而形成一个独立的C字符串；
- 连续分隔符会被视为一段，因此不会产生空`token`。

使用：

```c
char *token = strtok(input, " \t");
```

`strtok()` 会根据空格和制表符分割字符串。

第一次调用：

```c
strtok(input, " \t");
```

获得第一个单词。之后：

```c
strtok(NULL, " \t");
```

继续获取下一个单词。

直到返回 `NULL`，表示没有更多单词。

注意：

`strtok()` 会直接修改原字符串，把分隔符替换成 `'\0'`。

所以它不是创建了多个新的字符串，而是让 `argv` 中的指针分别指向原来 `input` 数组中的不同位置。

这也是为什么不需要为每个参数单独 `malloc()`。

**目前的局限：** 这种简单解析方式还不支持引号。

### 5.子进程执行命令

```c
execvp(argv[0], argv);
```

假设输入：

```b
ls -l
```

那么相当于：

```c
execvp("ls", argv);
```

它会通过 `PATH` 环境变量查找 `ls`，找到后执行。

如果成功，子进程就变成了 `ls` 程序。

如果失败：

```c
perror("execvp");
_exit(127);
```

`perror()` 会打印错误信息。

例如输入不存在的命令：

```
abc123
```

可能输出：

```
execvp: No such file or directory
```

这里为什么使用 `_exit()` 而不是 `exit()`？

因为子进程是通过 `fork()` 创建的，它继承了父进程的部分运行环境，包括标准 I/O 缓冲区。

使用 `_exit()` 可以直接终止子进程，不重复刷新继承的标准 I/O 缓冲区，也不会执行父进程的 `atexit()` 处理函数。

### 6.第四部分：父进程等待

```c
while (waitpid(pid, NULL, 0) == -1)
{
    if (errno == EINTR)
    {
        continue;
    }

    perror("waitpid");
    break;
}
```

这里比简单的：

```c
waitpid(pid, NULL, 0);
```

多了一层错误处理。

**`EINTR` 表示等待过程被信号中断。**

遇到这种情况，重新调用 `waitpid()`。

这样可以避免一次信号中断就导致父进程不再正确等待子进程。