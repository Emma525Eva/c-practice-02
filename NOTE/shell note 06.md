# shell note 06

## Linux目录与环境变量

### 1.Linux中的目录与当前工作目录

#### 1.当前工作目录

**当前工作目录（Current Working Directory，CWD）**

简单来说，就是一个进程当前所在的目录。

如，在终端输入：

```bash
cd /home
```

然后输入：

```bash
pwd
```

输出：

```b
/home
```

说明当前 Shell 所在的目录是 `/home`。

注意：**当前工作目录实际上是进程的一个属性**。

每个进程都有自己的当前工作目录。

`fork()` 创建子进程时，子进程会继承父进程的当前工作目录。

父进程和子进程最开始的工作目录相同，但它们之后可以分别改变自己的工作目录。

例如，子进程调用 `chdir("/tmp")`，不会改变父进程的工作目录。

#### 2.Linux 中的目录结构

Linux 使用树形目录结构。

常见目录：

| 目录    | 作用                                               |
| ------- | -------------------------------------------------- |
| `/`     | 根目录                                             |
| `/home` | 普通用户的家目录所在位置                           |
| `/root` | root 用户的家目录                                  |
| `/tmp`  | 临时文件目录                                       |
| `/etc`  | 系统配置文件目录                                   |
| `/bin`  | 常用命令程序目录（现代系统可能与 `/usr/bin` 合并） |
| `/usr`  | 系统程序、库和共享数据                             |
| `/var`  | 日志、缓存等可变数据                               |

例如：

```bash
cd /home
```

就是把当前工作目录切换到 `/home`。

### 2.chdir() —— 切换当前工作目录

#### 1. chdir() 是什么？

`chdir()` 是 Linux/POSIX 提供的系统接口。

作用：**改变调用它的进程的当前工作目录。**

函数原型：

```c
#include <unistd.h>
int chdir(const char *path);
```

参数：

- `const char *path`:表示想切换到哪个目录。

返回值：

- 0：成功；
- -1：失败。

#### 2. 简单示例

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    if (chdir("/tmp") == -1){
        perror("chdir");
        return 1;
    }
    printf("切换目录成功\n");
    return 0;
}
```

```c
if (chdir("/tmp") == -1)
```

调用 `chdir()`，尝试切换到 `/tmp`。如果失败，返回 `-1`。

```c
perror("chdir");
```

输出错误信息。

例如：

```
chdir: No such file or directory
```

表示目录不存在。

#### 3. chdir() 可以使用相对路径

例如：

```c
chdir("/home");
chdir("Documents");
```

第一条语句切换到 `/home`。

第二条语句尝试切换到：

```
/home/Documents
```

因为相对路径是相对于当前工作目录解释的。

还可以使用：

```c
chdir("..");
```

表示进入上一级目录。

```c
chdir(".");
```

表示切换到当前目录，实际上不会改变位置。

#### 4. chdir() 在 Shell 中有什么作用？

用户输入：

```bash
cd /tmp
```

Shell 解析出：

- 命令：`cd`
- 参数：`/tmp`

然后调用：

```c
chdir("/tmp");
```

这样 Shell 自己的当前工作目录就改变了。

后面用户输入：

```bash
ls
```

执行的 `ls` 子进程会继承新的工作目录 `/tmp`。

### 3.`getcwd()` —— 获取当前工作目录

#### 1. getcwd() 是什么？

`getcwd()` 的作用：**获取调用进程当前工作目录的绝对路径。**

函数原型：

```c
#include <unistd.h>
char *getcwd(char *buf, size_t size);
```

参数：

- `buf`:存储目录路径的缓冲区;
- `size`:缓冲区大小。

返回值：

- 成功：返回 `buf`。
- 失败：返回 `NULL`。

#### 2. 示例

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    char path[1024];
    if (getcwd(path, sizeof(path)) == NULL){
        perror("getcwd");
        return 1;
    }
    printf("当前目录：%s\n", path);
    return 0;
}
```

假设程序在：

```
/home/emma/C_Projects
```

运行。输出：

```
当前目录：/home/emma/C_Projects
```

#### 3. 为什么需要缓冲区？

看这段代码：

```c
char path[1024];
```

这里创建了一个字符数组，它的作用是保存获取到的路径。

例如：

```
/home/emma/C_Projects
```

在 C 语言中，字符串需要使用 `\0` 作为结束标志。

所以缓冲区必须足够大，才能保存完整路径以及结尾的 `\0`。

#### 4. getcwd() 和 pwd 有什么区别？

| 对比     | getcwd()     | pwd            |
| -------- | ------------ | -------------- |
| 类型     | C 函数       | Shell 命令     |
| 作用     | 获取当前目录 | 显示当前目录   |
| 使用方式 | C 程序调用   | 终端输入       |
| 返回结果 | 字符串指针   | 通常输出到终端 |

例如：

终端：

```bash
pwd
```

C 程序：

```c
getcwd(path, sizeof(path));
printf("%s\n", path);
```

两者都能让你知道当前工作目录。

### 4.getenv() —— 获取环境变量

#### 1. 什么是环境变量？

环境变量（Environment Variable）是**操作系统进程环境中的一组字符串信息。**

它们通常采用：

```
变量名=变量值
```

的形式。

例如：

```
PATH=/usr/local/bin:/usr/bin:/bin
HOME=/home/emma
USER=emma
SHELL=/bin/bash
```

这些变量保存了一些程序运行时需要的信息。

常见环境变量：

| 环境变量 | 作用                             |
| -------- | -------------------------------- |
| `PATH`   | 告诉程序到哪些目录查找可执行文件 |
| `HOME`   | 用户家目录                       |
| `USER`   | 当前用户名                       |
| `SHELL`  | 用户默认 Shell                   |
| `PWD`    | 当前工作目录的环境变量表示       |
| `LANG`   | 语言和区域设置                   |

注意：**环境变量属于进程环境，不等于 Linux 文件系统中的文件。**

#### 2. getenv() 是什么？

`getenv()` 用来获取指定环境变量的值。

函数原型：

```c
#include <stdlib.h>
char *getenv(const char *name);
```

参数：

- `name`:环境变量名称。

返回值：

- 找到：返回环境变量值的字符串指针。
- 没找到：返回 `NULL`。

#### 3. 示例：获取 HOME

```c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
    char *home = getenv("HOME");
    if (home == NULL){
        printf("HOME 不存在\n");
        return 1;
    }
    printf("家目录：%s\n", home);
    return 0;
}
```

可能输出：

```
家目录：/home/emma
```

注意：

```c
getenv("HOME");
```

这里传入的是环境变量名称，而不是：

```c
getenv("HOME=/home/emma");
```

#### 4. 获取 PATH

```c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
    char *path = getenv("PATH");
    if (path == NULL){
        printf("PATH 不存在\n");
        return 1;
    }
    printf("PATH=%s\n", path);
    return 0;
}
```

可能输出：

```
PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin
```

**PATH 中的多个目录使用冒号** `:` **分隔。**

### 5.setenv() —— 设置环境变量

#### 1. setenv() 是什么？

`setenv()` 用来设置或者修改环境变量。

函数原型：

```c
#include <stdlib.h>
int setenv(const char *name,const char *value,int overwrite);
```

参数：

- `name`:环境变量名称
- `value`:环境变量值
- `overwrite`:是否覆盖已经存在的变量

第三个参数非常重要。

- `1`：如果变量已经存在，就覆盖。
- `0`：如果变量已经存在，就不修改。

返回值：

- 成功：`0`
- 失败：`-1`

#### 2. 示例

```c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
    if (setenv("MY_NAME", "Emma", 1) == -1){
        perror("setenv");
        return 1;
    }
    printf("MY_NAME=%s\n", getenv("MY_NAME"));
    return 0;
}
```

输出：

```
MY_NAME=Emma
```

执行过程：

第一步：

```c
setenv("MY_NAME", "Emma", 1);
```

设置环境变量：

```c
MY_NAME=Emma
```

第二步：

```c
getenv("MY_NAME");
```

读取刚刚设置的环境变量。

第三步：

```c
printf();
```

输出结果。

#### 3. overwrite 的区别

假设已经存在：

```
MY_NAME=Emma
```

执行：

```c
setenv("MY_NAME", "Tom", 0);
```

由于第三个参数为 `0`，所以不覆盖。

结果：

```c
MY_NAME=Emma
```

如果执行：

```c
setenv("MY_NAME", "Tom", 1);
```

结果：

```c
MY_NAME=Tom
```

假设在终端中运行：

```bash
./test
```

 C 程序执行：

```c
setenv("MY_NAME", "Emma", 1);
```

**这个环境变量只会影响当前进程及其之后创建的子进程。**

它不会反过来修改启动它的终端 Shell 的环境变量。

为什么？

**因为子进程不能通过修改自己的环境，反向修改父进程的环境。**

这和前面 `chdir()` 的原理类似。

### 6.unsetenv() —— 删除环境变量

#### 1. unsetenv() 是什么？

作用：**删除指定的环境变量。**

函数原型：

```c
#include <stdlib.h>
int unsetenv(const char *name);
```

参数：

- `name`:需要删除的环境变量名称。

返回值：

- 成功：`0`
- 失败：`-1`

#### 2. 示例

```c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
    setenv("MY_NAME", "Emma", 1);
    printf("删除前：%s\n", getenv("MY_NAME"));
    if (unsetenv("MY_NAME") == -1){
        perror("unsetenv");
        return 1;
    }
    char *value = getenv("MY_NAME");
    if (value == NULL){
        printf("MY_NAME 已经不存在\n");
    }
    return 0;
}
```

输出：

```
删除前：Emma
MY_NAME 已经不存在
```

### 7.execvp() —— 根据 PATH 查找并执行程序

#### 1. execvp() 是什么？

`execvp()` 的作用：**根据 PATH 环境变量查找指定的可执行程序，然后执行它。**

函数原型：

```c
#include <unistd.h>
int execvp(const char *file, char *const argv[]);
```

参数：

- `file`:要执行的程序名称
- `argv[]`:程序的命令行参数数组

#### 2. 理解 argv

假设用户输入：

```bash
ls -l /home
```

解析后可以得到：

```
argv[0] = "ls";
argv[1] = "-l";
argv[2] = "/home";
argv[3] = NULL;
```

注意：**最后一个元素必须是 `NULL`，表示参数数组结束。**

#### 3. execvp() 示例

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    char *args[] = {
        "ls",
        "-l",
        "/home",
        NULL
    };
    execvp("ls", args);
    perror("execvp");
    return 1;
}
```

执行过程：

第一步：

```c
char *args[] = {
    "ls",
    "-l",
    "/home",
    NULL
};
```

创建参数数组。

第二步：

```c
execvp("ls", args);
```

执行 `ls` 程序。

它会通过 PATH 查找 `ls`。

例如在 PATH 的某个目录中找到：

```
/usr/bin/ls
```

然后加载并执行这个程序。

#### 4. 为什么 execvp() 后面的代码通常不会执行？

`execvp()` 成功后：**它会用新程序替换当前进程原来的程序映像。**

注意，不是创建一个新进程，而是替换当前进程正在运行的程序。

例如：

```c
printf("执行前\n");
execvp("ls", args);
printf("执行后\n");
```

如果执行成功，输出类似：

```
执行前
（ls 的输出）
```

不会输出：

```
执行后
```

因为原来的程序已经被替换了。

但**如果 `execvp()` 失败，它会返回 `-1`，所以后面的代码会继续执行。**

#### 5. execvp() 和 execve() 有什么区别？

| 函数       | 特点                                           |
| ---------- | ---------------------------------------------- |
| `execve()` | 需要指定程序路径、参数数组和环境变量数组       |
| `execvp()` | 可以通过 PATH 查找程序，使用调用进程的环境变量 |

例如：

```c
execvp("ls", args);
```

可以根据 PATH 查找 `ls`。

而：

```c
execve("/usr/bin/ls", args, environ);
```

需要指定程序的路径以及环境变量数组。

#### 6. 为什么 Shell 需要 execvp()？

假设用户输入：

```bash
ls -l
```

 Shell 需要完成：

1. 读取用户输入。
2. 解析命令。
3. 得到命令名称 `ls`。
4. 得到参数 `-l`。
5. 创建子进程。
6. 子进程调用 `execvp()`。
7. 父进程调用 `waitpid()` 等待子进程结束。

代码：

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
int main(void)
{
    char *args[] = {
        "ls",
        "-l",
        NULL
    };
    pid_t pid = fork();
    if (pid < 0){
        perror("fork");
        return 1;
    }
    if (pid == 0){
        // 子进程
        execvp(args[0], args);
        // 只有执行失败才会运行到这里
        perror("execvp");
        _exit(127);
    }
    else{
        // 父进程
        int status;
        if (waitpid(pid, &status, 0) == -1){
            perror("waitpid");
            return 1;
        }
        printf("命令执行结束\n");
    }
    return 0;
}
```

这里使用 `_exit(127)`，是因为子进程执行失败后应该直接退出，避免重复执行父进程原有程序的退出处理。

### 8.为什么 cd 不能通过 fork() 创建子进程执行？

#### 1. 错误的实现方式

假设 Shell 使用下面的代码：

```c
pid_t pid = fork();
if (pid == 0){
    chdir("/tmp");
}
else{
    wait(NULL);
}
```

实际执行过程是：

**执行前**

​        **Shell 父进程**

​        当前目录：`/home/emma`

fork()**创建子进程**

​       **父进程**                        **子进程**

​        Shell                          cd 命令

​        /home/emma         /tmp

 子进程调用 `chdir("/tmp")`，只改变自己的工作目录。

**子进程退出后**

​      **Shell 父进程**

​      仍然是 /home/emma

所以：

```bash
pwd
```

仍然输出：

```
/home/emma
```

#### 2. 正确的实现方式

`cd` 应该由 Shell 自己调用 `chdir()`。

例如：

```c
if (strcmp(args[0], "cd") == 0){
    if (args[1] == NULL){
        args[1] = getenv("HOME");
    }
    if (args[1] == NULL || chdir(args[1]) == -1){
        perror("cd");
    }
}
```

这里：

```c
strcmp(args[0], "cd") == 0
```

判断用户输入的命令是不是 `cd`。

```c
args[1]
```

表示用户输入的目标目录。

如果用户只输入：

```c
cd
```

则使用：

```c
getenv("HOME")
```

获取家目录。

最后：

```c
chdir(args[1]);
```

直接改变 Shell 自己的工作目录。

**注意：** 这是一个简化示例。正式实现还需要处理 `HOME` 不存在、参数数量、路径错误等情况。

### 9.Shell内置命令
Shell内置命令就是：**不需要创建子进程执行，而是由Shell自己直接处理的命令。**

常见的内置命令有：

| 命令   | 作用         | 主要使用的函数 |
| ------ | ------------ | -------------- |
| cd     | 切换目录     | chdir()        |
| pwd    | 显示当前目录 | getcwd()       |
| exit   | 退出Shell    | exit()         |
| export | 设置环境变量 | setenv()       |
| unset  | 删除环境变量 | unsetenv()     |

#### 1.cd——切换目录

用户输入：

```bash
cd /home
```

Shell调用：

```c
chdir("/home");
```

如果只输入：

```bash
cd
```

通常切换到：

```c
getenv("HOME");
```

#### 2.pwd——显示当前目录

用户输入：

```bash
pwd
```

Shell调用：

```c
char path[1024];
if(getcwd(path,sizeof(path))!=NULL){
 printf("%s\n",path);
}
```

> getcwd 函数原型：
>
> ```c
> char *getcwd(char *buf,size_t size);
> ```
>
> 参数：
>
> - `path`:存放当前工作目录的缓冲区地址，`getcwd`会把获取到的目录路径写入这个数组。
> - `sizeof(path)`：缓冲区总字节数。

注意：`pwd`也可以作为外部程序存在，但Shell自己实现一个内置版本更方便。

#### 3.exit——退出Shell

用户输入：

```bash
exit
```

Shell可以调用：

```c
exit(0);
```

退出当前Shell进程。

如果是自己写的Shell，通常还需要结束主循环。

#### 4.export——设置环境变量

用户输入：

```bash
export NAME=Emma
```

Shell需要解析出：

```
变量名：NAME
变量值：Emma
```

然后调用：

```c
setenv("NAME","Emma",1);
```

以后由 Shell 创建的子进程就可以通过：

```c
getenv("NAME");
```

获取这个变量。

#### 5. unset —— 删除环境变量

用户输入：

```bash
unset NAME
```

Shell 调用：

```c
unsetenv("NAME");
```

删除环境变量。

### 10.PATH：Shell 如何找到 ls、gcc、grep

假设在终端输入：

```bash
ls
```

为什么 Linux 知道要执行哪个 `ls`？

因为环境变量：

```
PATH
```

例如：

```
PATH=/usr/local/bin:/usr/bin:/bin
```

当执行：

```c
execvp("ls", args);
```

系统会根据 PATH 查找可执行文件。

可能找到：

```
/usr/bin/ls
```

然后执行它。
#### 1. 如果没有 PATH 会怎样

假设执行：

```c
execvp("myprogram", args);
```

但是 PATH 中没有对应程序所在目录。

那么执行就会失败。通常：

```c
execvp()
```

返回 `-1`，并设置 `errno`。

#### 2. 为什么有时候需要写 ./

假设当前目录中有一个程序：

```
myprogram
```

直接执行：

```bash
myprogram
```

可能会提示：

```
command not found
```

因为当前目录通常不在 PATH 中。所以需要：

```bash
./myprogram
```

这里：

- `.`: 表示当前目录。
- `/` :表示路径分隔符。
- `./myprogram` :表示当前目录中的 `myprogram`。

例如：

```c
execvp("./myprogram", args);
```

这时就不需要通过 PATH 搜索这个程序，而是直接执行指定相对路径。
