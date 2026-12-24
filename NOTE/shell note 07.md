# shell note 07

## 信号处理

### 一、什么是信号

#### 1.信号的概念

信号是**Linux** **操作系统提供的一种进程间通信机制**。

它可以理解为：**操作系统向进程发送的一种通知，告诉进程发生了某件事情。**

例如：

- 用户按下 Ctrl+C。
- 用户按下 Ctrl+Z。
- 另一个进程要求当前进程终止。
- 子进程执行结束。
- 程序发生非法内存访问。

这些情况都可能产生信号。

注意：

信号不是普通的函数调用，也不是普通的数据传输。它是一种**异步事件通知机制。**

异步，就是进程不需要主动询问信号是否到来，信号可能在任意合适的时机到达。

#### 2. 信号有什么特点？

主要有以下特点：

1. 信号可以由**键盘、操作系统或其他进程****产生**。
2. 信号可以**在进程运行期间到达**。
3. 大多数信号都**有默认处理方式**。
4. 程序可以**为部分信号设置自己的处理函数**。
5. 有些信号**无法被捕获、忽略或修改处理方式**。

例如：

```c
sleep(100);
```

即使程序正在执行 `sleep()`，也可能收到 SIGINT 信号。

### 二、常见的 Linux 信号

编写 Shell 时，下面这些信号尤其重要。

| 信号    | 编号（常见 Linux） | 作用                             |
| ------- | ------------------ | -------------------------------- |
| SIGINT  | 2                  | 中断进程，通常由 Ctrl+C 产生     |
| SIGTERM | 15                 | 请求进程正常终止                 |
| SIGCHLD | 17                 | 子进程状态发生变化               |
| SIGTSTP | 20                 | 终端暂停信号，通常由 Ctrl+Z 产生 |
| SIGCONT | 18                 | 让暂停的进程继续运行             |
| SIGKILL | 9                  | 强制终止进程                     |
| SIGSTOP | 19                 | 强制暂停进程                     |

注意：信号编号在不同 Unix 系统中可能不同，以上是常见 Linux 编号。

#### 1. SIGINT：中断信号

`SIGINT` 的全称是 Interrupt Signal。

通常由用户按下：

```bash
Ctrl + C
```

产生。例如：

```bash
sleep 100
```

运行后按下 Ctrl+C。相当于终端向当前前台进程组发送 `SIGINT`。

默认情况下，收到 `SIGINT` 的进程会终止。

**Ctrl+C 并不是直接调用 sleep 的退出函数，而是产生 SIGINT 信号。**

进程收到信号后，根据自己的信号处理设置决定如何响应。

#### 2. SIGTERM：终止请求信号

`SIGTERM` 的意思是 Termination。

它表示：**请求一个进程正常退出。**

例如：

```bash
kill -15 1001
```

表示向 PID 为 1001 的进程发送 `SIGTERM`。

也可以写成：

```bash
kill -TERM 1001
```

为什么叫请求，而不是强制？

因为进程可以捕获 `SIGTERM`，并在退出前进行清理。

例如：

- 释放动态申请的内存。
- 关闭文件。
- 保存数据。
- 清理临时资源。

`SIGTERM` 和 `SIGKILL` 的区别：

| SIGTERM        | SIGKILL        |
| -------------- | -------------- |
| 请求正常退出   | 强制终止       |
| 可以捕获       | 无法捕获       |
| 可以忽略       | 无法忽略       |
| 可以自定义处理 | 不能自定义处理 |

例如：

```bash
kill -9 1001
```

这里的 `-9` 就表示发送 `SIGKILL`。

不要把 `SIGKILL`当作普通的退出方式。通常应先尝试 `SIGTERM`。

#### 3. SIGCHLD：子进程状态变化信号

先看下面的代码：

```c
pid_t pid = fork();
if (pid == 0){
    printf("我是子进程\n");
    exit(0);
}
else{
    printf("我是父进程\n");
}
```

这里：

- 父进程调用 `fork()`。
- 子进程执行代码。
- 子进程退出。
- 父进程需要知道子进程的状态。

当子进程终止或者发生某些状态变化时，操作系统会向父进程发送 `SIGCHLD`。

Shell 可以利用 `SIGCHLD `知道子进程发生了变化。

例如：

```bash
sleep 5
```

五秒后 sleep 结束。

Shell 需要知道：

- 子进程是否退出？
- 子进程是否正常退出？
- 子进程的退出状态是什么？
- 是否存在已经退出但尚未回收的子进程？

这些都和 `SIGCHLD` 有关。

#### 4. SIGTSTP：暂停信号

`SIGTSTP `的全称是 Terminal Stop。

通常由用户按下：

```bash
Ctrl + Z
```

产生。例如：

```bash
sleep 100
```

运行期间按下 `Ctrl+Z`。程序会暂停，而不是退出。之后可以使用：

```bash
fg
```

让暂停的任务回到前台。或者：

```bash
bg
```

让暂停的任务在后台继续运行。

### 三、signal() 函数

#### 1.函数原型

```c
#include <signal.h>
void (*signal(int signum,void(*handler)(int)))(int);
```

参数：

- `signum`:要处理的信号；
- `handler`:收到信号后执行的处理方式。

返回值：

- 成功：返回之前设置的信号处理方式；
- 失败：返回`SIG_ERR`。

#### 2.示例

```c
#include <stdio.h>
#include <signal.h>
#include <unistd.h>
void handle_sigint(int sig)
{
    printf("收到 SIGINT 信号！\n");
}
int main(void)
{
    signal(SIGINT, handle_sigint);
    while (1)
    {
        printf("程序正在运行...\n");
        sleep(1);
    }
    return 0;
}
```

编译：

```bash
gcc -Wall -Wextra -std=c11 signal.c -o signal
```

运行：

```bash
./signal
```

按下 `Ctrl+C`。

可能看到：

```
程序正在运行...
程序正在运行...
程序正在运行...
收到 SIGINT 信号！
程序正在运行...
```

发现：**按下 Ctrl+C 后，程序没有退出。**

因为使用：

```c
signal(SIGINT, handle_sigint);
```

告诉操作系统：收到` SIGINT `时，执行 `handle_sigint()`，而不是执行默认的终止操作。

#### 3. signal() 的特殊参数

`signal()` 的第二个参数除了函数指针，还可以使用两个特殊值。

**SIG_DFL**

表示使用默认处理方式。

```c
signal(SIGINT, SIG_DFL);
```

例如 `SIGINT` 的默认行为就是终止进程。

**SIG_IGN**

表示忽略这个信号。

```c
signal(SIGINT, SIG_IGN);
```

运行程序后按 `Ctrl+C`，程序通常不会因为 `SIGINT` 而退出。

注意：**`SIGKILL`和 `SIGSTOP` 不能被忽略，也不能被捕获**。

### 四、`sigaction()` 函数
