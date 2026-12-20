# shell note 04

## Linux进程间通信与管道（IPC）

### 一、进程间通信

IPC 是 Inter-Process Communication 的缩写，中文是**进程间通信**。

常见的进程间通信方式有：

| 通信方式      | 作用                   |
| ------------- | ---------------------- |
| 管道 pipe     | 传递字节流             |
| 命名管道 FIFO | 不相关的进程之间通信   |
| 消息队列      | 以消息为单位传递数据   |
| 共享内存      | 多个进程访问同一块内存 |
| 信号 Signal   | 通知进程发生了某个事件 |
| Socket        | 本机或网络上的进程通信 |

### 二、管道

例如：

```bash
ls | grep txt
```

这条命令包含两个程序：

```bash
ls
```

列出当前目录的文件。

```bash
grep txt
```

从输入内容中筛选包含 `txt` 的行。

中间的：

```bash
|
```

就是管道符。它的作用是：

**将左边命令的标准输出，连接到右边命令的标准输入。**

例如，当前目录有：

```
hello.txt
main.c
test.txt
photo.png
```

执行：

```bash
ls | grep txt
```

结果：

```
hello.txt
test.txt
```

### 三、`pipe()`函数

#### 1.作用

`pipe()`用来创建一个匿名管道。

原型：

```c
#include <unistd.h>
int pipe(int pipefd[2]);
```

参数：

- `pipefd[2]`：一个长度为2的整数数组。
- 调用成功后，`pipefd[0]`表示管道的读端，`pipefd[1]`表示管道的写端。

#### 2.基本使用

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    int pipefd[2];
    if (pipe(pipefd) == -1){
        perror("pipe");
        return 1;
    }
    printf("read fd = %d\n", pipefd[0]);
    printf("write fd = %d\n", pipefd[1]);
    close(pipefd[0]);
    close(pipefd[1]);
    return 0;
}
```

编译：

```bash
gcc -Wall -Wextra -std=c11 pipe.c -o pipe
```

运行：

```bash
./pipe
```

这里：

```c
pipe(pipefd);
```

就创建了一条管道。

注意：管道本身并不是一个普通文件，而是由 Linux 内核维护的一段缓冲区。

### 四、`fork()`与管道结合

**`fork()`的作用**：

`fork()`创建一个子进程。

例如：

```c
pid_t pid = fork();
```

执行之后：

- 父进程继续执行。
- 子进程也从 `fork()` 后面的位置开始执行。

**fork() 创建子进程时，子进程会继承父进程打开的文件描述符。**

例如：

```c
int pipefd[2];
pipe(pipefd);
fork();
```

创建管道之后再调用 `fork()`。

父进程和子进程都会拥有这两个文件描述符的副本。

这就意味着：父进程可以向管道写数据，子进程可以从管道读取数据。

### 五、`dup2()`函数

函数原型：

```c
#include <unistd.h>
int dup2(int oldfd, int newfd);
```

作用：**让 newfd 指向 oldfd 所指向的同一个打开文件描述。**

例如：

```c
dup2(pipefd[1], STDOUT_FILENO);
```

其中：

```c
STDOUT_FILENO
```

就是：

```c
1
```

所以：

```c
dup2(pipefd[1], 1);
```

意思是：**把标准输出（1）重定向到管道的写端。**

原本：

```
printf() → 终端
```

执行后：

```
printf() → 管道
```

注意，`printf()` 本身并没有改变。改变的是标准输出所连接的位置。

```c
dup2(pipefd[0], STDIN_FILENO);
```

意思是：把标准输入（0）重定向到管道的读端。

原本：

```
scanf() → 键盘
```

现在：

```
scanf() → 管道
```

这样，程序就可以从管道读取另一个进程发送的数据。

