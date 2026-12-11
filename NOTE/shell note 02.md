# shell note 02

## **Linux 进程管理**

### 1.进程

#### **1.程序**

程序就是存储在磁盘上的一份可执行文件。

例如，在 Ubuntu 终端输入：

```
ls
```

系统会找到对应的 `ls` 可执行程序。它本身只是一个存储在磁盘上的文件。

其他例子：

```
/bin/ls
/usr/bin/gcc
/usr/bin/python3
```

这些都是程序。

#### 2.进程

进程就是程序运行起来之后的一个执行实例。

例如：

```
./my_program
```

当执行这个程序时，Linux 会为它创建一个进程。

这个进程拥有：

- PID（进程编号）
- 内存空间
- 打开的文件
- CPU 执行状态
- 寄存器状态
- 当前工作目录
- 环境变量等信息

一个程序可以同时运行多次，产生多个进程。

例如：

```
sleep 100 &
sleep 100 &
```

这里运行了两个 `sleep` 进程。它们执行的是同一个程序，但是 PID 不同。

**程序是静态的文件，进程是动态的执行实例。**

### 2.父进程和子进程

Linux中的进程通常具有父子关系。

一个进程可以创建另一个进程：

- 创建者叫父进程。
- 被创建的进程叫子进程。

例如：

```
PID 1000：Shell
    |
    | fork()
    |
    +---- PID 1001：子进程
```

这里：

- Shell 是父进程。
- PID 1001 是子进程。
- 子进程由 Shell 创建。

例如在 Ubuntu 终端输入：

```
ls -l
```

执行过程大致是：

```
bash（Shell）
   |
   | fork()
   |
   +---- 子进程
            |
            | exec()
            |
            +---- 执行 ls -l
```

Shell 创建子进程，然后让子进程执行 `ls`。

注意：`exec()` 不会再创建一个新进程，而是替换当前进程执行的程序。

### 3.PID

PID全称：**Process ID（进程标识符）**

Linux 使用 PID 来区分不同进程。

例如：

```
PID     进程
----------------
1       systemd
800     bash
801     ls
802     sleep
```

每个正在运行的普通进程都有自己的 PID。PID 通常是一个正整数，由 Linux 内核分配。

#### 1.`getpid()`：获取当前进程PID

函数原型：

```c
#include <sys/types.h>
#include <unistd.h>
pid_t getpid(void);
```

作用：获取当前进程自己的PID。

返回值：

- 成功：返回当前进程PID
- 该函数正常情况下不会失败

示例：

```c
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
int main(void)
{
 printf("当前进程 PID:%d\n",(int)getpid());
 return 0;
}
```

编译：

```
gcc process.c -o process
```

运行：

```
./process
```

可能输出：

```
当前进程 PID：12345
```

每次重新运行，PID 通常会发生变化。

#### 2.`getppid()`:获取父进程PID

函数原型

```c
#include <sys/types.h>
#include <unistd.h>
pid_t getppid(void);
```

作用：获取当前进程的父进程PID。

示例：

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
 printf("当前进程PID:%d\n",(int)getpid());
 printf("父进程PID:%d\n",(int)getppid());
 return 0;
}
```

可能输出：

```
当前进程 PID：12345
父进程 PID：12000
```

这说明：

```
父进程 PID：12000
       |
       |
子进程 PID：12345
```

这里的父进程可能是你正在使用的 Shell。

### 4.进程状态

进程并不是一直处于运行状态。

Linux进程在生命周期中会经历不同状态。

常见状态如下：

| 状态 | 含义         |
| ---- | ------------ |
| R    | 运行或就绪   |
| S    | 可中断睡眠   |
| D    | 不可中断睡眠 |
| T    | 停止或被跟踪 |
| Z    | 僵尸状态     |
| I    | 空闲内核线程 |

#### 1.R：运行状态

表示进程正在CPU上执行，或者已经准备好等待CPU调度。

例如：

```bash
yes
```

这个命令会持续输出字符，通常会处于R状态。

#### 2.S：可中断睡眠状态

表示进程暂时不需要CPU，正在等待某个事件。

例如:

```bash
sleep 100
```

它大部分时间会处于S状态。因为它正在等待计时结束。

#### 3.D：不可中断睡眠状态

通常表示进程正在等待某些内核I/O操作完成。

例如，等待某些磁盘或设备操作。

这种状态通常不能通过普通信号立即打断。

#### 4.T：停止状态

例如，执行

```bash
sleep 100
```

然后按`Ctrl + Z`，进程就会被暂停。此时通常显示为T状态。

#### 5.Z：僵尸状态

后面讲解

#### 6.如何查看进程状态

使用：

```bash
ps -ef
```

或者

```bash
ps aux
```

或者

```bash
ps -o pid,ppid,stat,cmd
```

可以看到：

```bash
PID    PPID   STAT   CMD
1000   900    S      bash
1001   1000   R      ./process
1002   1000   S      sleep 100
```

其中：

- PID：当前进程编号。
- PPID：父进程编号。
- STAT：进程状态。
- CMD：运行的命令。

### 5.进程退出状态

进程状态不等于进程退出状态。

进程状态表示进程目前处于u什么运行阶段。

进程退出状态表示程序结束时向父进程报告的结果。

例如：

```bash
ls
```

执行成功后，通常返回：

```bash
0
```

如果执行失败，例如：

```bash
ls /not_exist_directory
```

通常返回非零值。

#### 1.退出状态的含义

一般约定:

| 退出码 | 含义               |
| ------ | ------------------ |
| 0      | 执行成功           |
| 非0    | 执行失败或其他结果 |

#### 2.shell如何获取退出状态

使用：

```bash
echo $?
```

例如：

```bash
ls
echo $?
```

输出：

```
0
```

再执行：

```bash
ls /abc123
echo $?
```

可能输出：

```
2
```

这里 `$?` 是 Shell 的特殊变量，表示上一条前台命令的退出状态。

#### 3.C程序如何设置退出状态

例如：

```c
#include <stdlib.h>
int main(void)
{
    return 0;
}
```

返回 0，表示成功。

再看：

```c
int main(void)
{
    return 1;
}
```

返回 1，表示失败或某种非成功结果。

也可以使用：

```c
#include <stdlib.h>
exit(0);
```

或者：

```c
#include <unistd.h>
_exit(0);
```

`exit()` 和 `_exit()` 有区别，后面讲解。

### 6.`fork()`：创建子进程

#### 1.`fork()`是什么

`fork()`时Linux提供的系统调用接口，用来创建一个新的子进程。

函数原型：

```c
#include <sys/types.h>
#include <unistd.h>
pid_t fork(void);
```

调用`fork()`后，系统会创建一个新的进程。

原来的进程叫父进程，新创建的叫子进程。

**fork（）调用一次，会产生两个进程继续执行后面的代码。**

例如：

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
 printf("开始执行\n");
 fork();
 printf("执行结束\n");
 return 0;
}
```

可能输出:

```
开始执行
执行结束
执行结束
```

为什么会输出两次？

因为：

```c
fork();
```

执行前，只有一个进程：

```
进程 A
```

执行后，变成两个进程：

```
进程 A（父进程）
    |
    +---- 进程 B（子进程）
```

父进程和子进程都会从 `fork()` 后面的代码继续执行。所以：

```c
printf("执行结束\n");
```

被执行了两次。

注意：**父子进程谁先执行是不确定的，取决于操作系统调度。**

#### 2.`fork()`的返回值

`fork()`有三种返回情况：

| 返回值 | 说明                                      |
| ------ | ----------------------------------------- |
| 大于0  | 当前代码运行在父进程中，返回值是子进程PID |
| 等于0  | 当前代码运行在子进程中                    |
| 等于-1 | 创建子进程失败                            |

因此，可以利用返回值区分父子进程

```c
pid_t pid=fork();
if(pid==0){
  //子进程
}
else if(pid>0){
  //父进程
}
else{
  //创建失败
}
```

`fork()` 之后，父进程和子进程都会执行后面的代码，但它们得到的返回值不同。

#### 3.`fork()`完整示例

```c
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
int main(void)
{
    pid_t pid = fork();
    if (pid < 0){
        perror("fork");
        return 1;
    }
    else if (pid == 0){
        printf("我是子进程\n");
        printf("我的 PID：%d\n", (int)getpid());
        printf("我的父进程 PID：%d\n", (int)getppid());
    }
    else{
        printf("我是父进程\n");
        printf("我的 PID：%d\n", (int)getpid());
        printf("我的子进程 PID：%d\n", (int)pid);
    }
    return 0;
}
```

编译：

```bash
gcc process.c -o process
```

运行：

```bash
./process
```

可能输出：

```
我是父进程
我的 PID：1000
我的子进程 PID：1001
我是子进程
我的 PID：1001
我的父进程 PID：1000
```

也可能子进程先输出。

这段代码说明：

- 父进程通过 `getpid()` 获取自己的 PID。
- 父进程通过 `fork()` 的返回值获取子进程 PID。
- 子进程通过 `getpid()` 获取自己的 PID。
- 子进程通过 `getppid()` 获取父进程 PID。