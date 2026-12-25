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

#### 1.函数原型

```c
#ilnclude <signal.h>
int sigaction(int signum,const struct sigaction *act,struct sigaction *oldact);
```

参数：

- `signum`：要处理的信号；
- `act`：新的信号处理设置；
- `oldact`：保存原来的信号处理设置。

返回值：

- 成功：0
- 失败：-1

#### 2.`struct sigaction`结构体

```c
struct sigaction{
 void(*sa_handler)(int);
 sigset_t sa_mask;
 int sa_flags;
 void(*sa_sigaction)(int,siginfo_t *,void *);
};
```

不同系统的定义可能略有差异，这里展示的是主要成员。

**1.`sa_handler`**

指定收到信号后调用哪个函数。

```c
action.sa_handler=handle_sigint;
```

**2.`sa_mask`**

指定执行信号处理函数期间，暂时阻塞哪些信号。

例如：

```c
sigemptyset(&action.sa_mask);
```

表示清空信号屏蔽集合。

**3.`sa_flags`**

指定信号处理的附加选项。

常见的有：

- `SA_RESTART`:对于支持自动重启的系统调用，在信号处理后尝试自动重新启动。
- `SA_SIGINFO`:使用更详细的信号处理函数。

**4.`sa_sigaction`**

当设置了 `SA_SIGINFO` 时，可以使用这个成员，接收更详细的信号信息。

#### 3. 使用 sigaction() 的完整示例

```c
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>

void handle_sigint(int sig)
{
    (void)sig;
    write(STDOUT_FILENO, "收到 SIGINT！\n", 19);
}

int main(void)
{
    struct sigaction action = {0};

    action.sa_handler = handle_sigint;

    sigemptyset(&action.sa_mask);

    action.sa_flags = SA_RESTART;

    if (sigaction(SIGINT, &action, NULL) == -1)
    {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    while (1)
    {
        printf("程序正在运行...\n");
        sleep(1);
    }

    return EXIT_SUCCESS;
}
```

信号处理函数中使用了：

```c
write(STDOUT_FILENO, "收到 SIGINT！\n", 19);
```

而不是：

```c
printf("收到 SIGINT！\n");
```

为什么？

因为信号处理函数有特殊限制。

**`printf()` 不是异步信号安全函数。**

如果信号恰好在 `printf()` 内部执行到一半时到达，再次调用 `printf()` 可能导致不可预期的问题。

而 **`write()` 是异步信号安全函数**。

### 五、kill() 函数

#### 1. 函数原型

```c
#include <sys/types.h>
#include <signal.h>
int kill(pid_t pid,int sig);
```

参数：

- `pid`:目标进程或进程组；
- `sig`:要发送的信号。

返回值：

- 成功：0
- 失败：-1

#### 2. 向指定进程发送信号

例如：

```c
kill(1001, SIGINT);
```

表示向 PID 为 1001 的进程发送 SIGINT。

相当于：

```bash
kill -2 1001
```

#### 3. kill() 不一定是杀死进程

虽然函数叫 `kill()`，但它的作用其实是**发送信号**。

如：

```c
kill(1001, SIGSTOP);
```

它会暂停进程，而不是终止进程。

再例如：

```c
kill(1001, SIGCONT);
```

它会让暂停的进程继续运行。

还有一个特殊用法：

```c
kill(1001, 0);
```

这里并不是发送一个实际的终止或暂停信号，而是检查是否存在该进程，以及当前进程是否有权限向它发送信号。

#### 4. kill() 的进程组参数

`kill()` 不仅可以向单个进程发送信号，还可以向进程组发送信号。

例如：

```c
kill(-1001, SIGINT);
```

表示向进程组 ID 为 1001 的进程组发送 SIGINT。

这里的负号非常重要。

因为一个 Shell 命令可能不止一个进程。

例如：

```bash
ls | grep txt | sort
```

这条命令会创建多个进程。

如果用户按下 Ctrl+C，Shell 通常需要向整个前台进程组发送 SIGINT，而不是只终止其中一个进程。

### 六、前台进程和后台进程
#### 1. 前台进程

前台进程就是**当前占用终端交互控制权的任务**。

例如：

```bash
sleep 100
```

执行之后，终端暂时被 `sleep` 占用。

不能直接在同一个 Shell 提示符下输入其他命令。必须等待它结束，或者暂停它。

#### 2. 后台进程

后台进程是**在后台运行的任务**。

例如：

```bash
sleep 100 &
```

**最后的 `&` 表示在后台执行。**

终端可能显示：

```
[1] 12345
```

其中：

- `1`：作业编号（Job ID）。
- `12345`：进程 PID。

此时 Shell 会立即返回提示符。可以继续输入其他命令。

例如：

```bash
sleep 100 &
ls
```

`sleep`在后台运行，而` ls` 可以立即执行。

#### 3. 前台和后台的区别

| 对比                      | 前台任务       | 后台任务   |
| ------------------------- | -------------- | ---------- |
| 是否占用终端交互控制权    | 是             | 否         |
| 是否能直接接收终端 Ctrl+C | 通常可以       | 通常不可以 |
| Shell 是否立即返回提示符  | 通常不会       | 会         |
| 是否可以切换到前台        | 本身已经在前台 | 可以       |

注意：

后台任务并不代表它不能收到信号。仍然可以通过 `kill()` 向后台进程发送 `SIGTERM` 等信号。

### 七、进程组（Process Group）

一个进程组可以包含多个进程。

例如：

```bash
ls | grep txt | sort
```

Shell 可能创建三个进程：

- ls
- grep
- sort

它们共同组成一个进程组。

进程组的好处：**可以一次性向一组进程发送信号。**

例如：

```c
kill(-2000, SIGINT);
```

可以向这个进程组中的所有进程发送 SIGINT。

**进程组相关函数**

Shell 实现中经常用到：

```c
setpgid()
getpgid()
getpgrp()
tcsetpgrp()
tcgetpgrp()
```

分别理解：

| 函数          | 作用                    |
| ------------- | ----------------------- |
| `setpgid()`   | 设置进程所属的进程组    |
| `getpgid()`   | 获取指定进程的进程组 ID |
| `getpgrp()`   | 获取当前进程组 ID       |
| `tcsetpgrp()` | 设置终端的前台进程组    |
| `tcgetpgrp()` | 获取终端的前台进程组    |

其中最重要的是：

```c
tcsetpgrp()
```

它可以让终端把前台控制权交给指定进程组。

例如：

Shell 创建了一个子进程组后，需要将终端控制权交给这个进程组。

这样用户按下 Ctrl+C 时，终端就会把 SIGINT 发送给正确的前台进程组。

### 八、终端如何处理 Ctrl+C 和 Ctrl+Z 

通常是：

```
用户按下 Ctrl+C
      ↓
终端驱动识别 Ctrl+C
      ↓
终端驱动产生 SIGINT
      ↓
发送给终端的前台进程组
      ↓
前台进程组中的进程收到 SIGINT
      ↓
进程按照自己的信号处理方式响应
```

因此，Shell 不一定需要自己捕获 `Ctrl+C` 再调用 `kill()`。

**真正负责将 `Ctrl+C`转化为 `SIGINT` 并发送给前台进程组的是终端驱动。**

`Ctrl+Z` 的过程类似，只不过产生的是 `SIGTSTP`。

这也解释了为什么 Shell 必须管理前台进程组。

### 九、作业控制（Job Control）

它允许用户：

- 运行前台任务。
- 运行后台任务。
- 暂停前台任务。
- 恢复暂停的任务。
- 把后台任务切换到前台。
- 把暂停的任务放到后台继续执行。

常见命令：

| 命令        | 作用                       |
| ----------- | -------------------------- |
| `command`   | 前台执行                   |
| `command &` | 后台执行                   |
| `jobs`      | 查看当前 Shell 的作业      |
| `fg`        | 将作业切换到前台           |
| `bg`        | 让暂停的作业在后台继续运行 |
| `kill`      | 向进程或进程组发送信号     |

#### 1. jobs

例如：

```bash
sleep 100 &
sleep 200 &
jobs
```

可能输出：

```
[1] Running    sleep 100 &
[2] Running    sleep 200 &
```

这里的 `[1]` 和 `[2]` 是作业编号，不是 PID。

#### 2. fg

将后台任务切换到前台：

```bash
fg %1
```

表示将作业 1 切换到前台。

#### 3. bg

让暂停的任务在后台继续运行：

```bash
bg %1
```

例如：

```bash
sleep 100
```

按 `Ctrl+Z` 后：

```bash
[1]+ Stopped    sleep 100
```

然后执行：

```bash
bg %1
```

它就会在后台继续运行。

### 十、SIGCHLD 和 waitpid()：Shell 如何回收子进程

```c
wait()
waitpid()
```

它们的作用是等待子进程状态变化，并回收已经终止的子进程。

例如：

```c
pid_t pid = fork();

if (pid == 0)
{
    printf("子进程运行中\n");
    exit(0);
}
else
{
    waitpid(pid, NULL, 0);
    printf("子进程已经结束\n");
}
```

父进程通过 `waitpid()` 等待子进程结束。

但是 Shell 有时还要管理多个后台任务。如果 Shell 一直等待某个子进程，就可能无法及时处理其他工作。

因此可以结合 `SIGCHLD`。

#### 1. SIGCHLD 的处理思路

```
Shell 创建子进程
       ↓
子进程在后台运行
       ↓
子进程结束
       ↓
操作系统发送 SIGCHLD
       ↓
Shell 得知子进程状态发生变化
       ↓
调用 waitpid() 回收子进程
       ↓
更新作业状态
```

#### 2. waitpid() 的重要参数

```
waitpid(pid, &status, WNOHANG);
```

这里的 `WNOHANG` 非常重要。

它表示：**如果没有子进程已经发生可报告的状态变化，就立即返回，而不是一直阻塞等待。**

返回值：

- 大于 0 : 已经获取到状态变化的子进程 PID
- 0 : 当前没有可报告的状态变化
- -1 : 出错

还可以使用：

```c
WUNTRACED
```

让 `waitpid()` 也报告子进程被暂停的状态。

以及：

```c
WCONTINUED
```

让它报告子进程恢复运行的状态。

#### 3. 一个简单的 SIGCHLD 示例

```c
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

void handle_sigchld(int sig)
{
    (void)sig;

    int status;

    while (waitpid(-1, &status, WNOHANG) > 0)
    {
        /* 回收已经结束的子进程 */
    }
}

int main(void)
{
    struct sigaction action = {0};

    action.sa_handler = handle_sigchld;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART | SA_NOCLDSTOP;

    sigaction(SIGCHLD, &action, NULL);

    pid_t pid = fork();

    if (pid == 0)
    {
        printf("子进程开始运行\n");
        sleep(2);
        printf("子进程结束\n");
        exit(0);
    }

    printf("父进程继续运行\n");

    while (1)
    {
        pause();
    }

    return 0;
}
```

这个例子展示了基本思路，不过要注意：

- 信号处理函数中调用 `waitpid()` 是安全的。
- 但不能在信号处理函数中随意使用 `printf()`、`malloc()` 等不保证异步信号安全的函数。
- `SIGCHLD` 可能合并，不能假设每个子进程状态变化都对应一次独立的信号。
- 真实 Shell 还需要处理子进程暂停、继续以及多个作业之间的状态同步。

另外，实际 Shell 中通常会把 `SIGCHLD` 处理函数设计得更简单，通过设置标志或使用自管道（`self-pipe`）等方式，在主循环中统一处理作业状态。

### 
