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

  #### 4.`fork()`创建的子进程拥有自己的内存空间

例如：

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    int num = 10;
    pid_t pid = fork();
    if (pid == 0){
        num = 100;
        printf("子进程 num = %d\n", num);
    }
    else if (pid > 0){
        printf("父进程 num = %d\n", num);
    }
    return 0;
}
```

可能输出：

```c
子进程 num = 100
父进程 num = 10
```

因为父进程和子进程拥有相互独立的虚拟地址空间。

虽然子进程刚创建时，拥有父进程内存内容的逻辑副本，但修改子进程的变量不会影响父进程。

Linux 通常使用一种技术：**写时复制（Copy-On-Write，COW）。**

简单理解：

- fork 刚完成时，父子进程可以共享相同的物理内存页。
- 当其中一个进程尝试修改内存时，内核再复制相应的内存页。
- 父子进程最终拥有互不影响的内存内容。

所以` fork()` 并不意味着立即复制整个进程的所有物理内存。

### 7.`exec()`系列：执行其他程序

#### 1.`exec()`是什么

`exec()`系列函数的作用是：**让当前进程执行另一个程序，替换当前进程原来的程序映像。**

例如：

```c
execlp("ls","ls","-l",NULL);
```

表示让当前程序执行：

```bash
ls -l
```

注意：`exec()`不会创建新的进程，它只是让当前进程换成另一个程序。

例如，原来：

```
PID 1000
程序：my_program        
```

执行：

```bash
execlp("ls", "ls", "-l", NULL);
```

之后：

```
PID 1000
程序：ls
```

PID 没有改变。改变的是进程正在执行的程序。

#### 2.为什么叫`exec()`系列

因为它并不只有一个函数，而是一组函数。

常见的有：

| 函数     | 主要特点                             |
| -------- | ------------------------------------ |
| execl()  | 参数通过列表传递                     |
| execv()  | 参数通过数组传递                     |
| execlp() | 可以通过PATH搜索程序                 |
| execvp() | 数组传参，可以通过PATH搜索           |
| execle() | 列表传参，可以指定环境变量           |
| execve() | 底层系统调用接口，指定参数和环境变量 |

它们最终都用于执行另一个程序。

#### 3.`execlp()`详细讲解

函数原型：

```c
#include <unistd.h>
int execlp(const char *file,const char *arg,...,(char *)NULL);
```

例如：

```c
execlp("ls", "ls", "-l", NULL);
```

逐个分析：

```c
execlp(
    "ls",    // 要执行的程序名称
    "ls",    // argv[0]
    "-l",    // argv[1]
    NULL     // 参数结束标志
);
```

第一个 `"ls"` 表示要查找并执行的程序。

第二个 `"ls"` 是传给程序的 `argv[0]`，通常表示程序名称。

`"-l"` 是传给 ls 的第一个实际命令行参数。

`NULL` 表示参数列表结束。

为什么使用 `execlp()` 而不是直接执行 `"ls"` 文件路径？

因为 `p` 表示会按照环境变量 `PATH` 搜索可执行程序。

所以：

```c
execlp("ls", "ls", "-l", NULL);
```

可以找到系统中的 `ls`。

而：

```c
execl("/bin/ls", "ls", "-l", NULL);
```

则指定了明确的路径。

#### 4.`exec()`执行成功后，会发生什么

`exec()`执行成功后，不会返回原来的C代码。

例如：

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    printf("准备执行 ls\n");
    execlp("ls", "ls", "-l", NULL);
    printf("执行结束\n");
    return 0;
}
```

如果 `execlp()` 成功执行，那么：

```c
printf("执行结束\n");
```

不会执行。

因为原来的程序映像已经被替换了。

但是，如果执行失败，`execlp()` 会返回 `-1`，原程序会继续执行。

因此实际编程时应该这样写：

```c
execlp("ls", "ls", "-l", NULL);
perror("execlp");
```

这里 `perror()` 用于输出执行失败的原因。

### 8.`wait()`：等待子进程结束

#### 1.`wait()`是什么

函数原型：

```c
#include <sys/types.h>
#include <sys/wait.h>
pid_t wait(int *status);
```

作用：**等待一个子进程结束，并获取它的推出信息。**

例如：

```c
wait(NULL)
```

表示：等待任意一个子进程结束，不需要获取退出状态信息。

#### 2.为什么需要`wait()`

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    pid_t pid = fork();
    if (pid == 0){
        printf("子进程正在执行\n");
        sleep(3);
        printf("子进程执行完毕\n");
    }
    else if (pid > 0){
        printf("父进程执行完毕\n");
    }
    return 0;
}
```

这里父进程没有等待子进程。可能出现：

```
父进程执行完毕
子进程正在执行
```

父进程先结束了，子进程还在运行。

如果希望父进程等待子进程，就使用：

```c
wait(NULL);
```

修改为：

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
int main(void)
{
    pid_t pid = fork();
    if (pid == 0){
        printf("子进程正在执行\n");
        sleep(3);
        printf("子进程执行完毕\n");
    }
    else if (pid > 0){
        wait(NULL);
        printf("父进程执行完毕\n");
    }
    return 0;
}
```

这时执行顺序一定是：

```
子进程正在执行
等待 3 秒
子进程执行完毕
父进程执行完毕
```

这里要理解：

父进程调用 `wait()` 后，如果子进程还没有结束，父进程就会阻塞等待。

如果子进程已经结束，`wait()` 可以立即返回。

#### 3.`wait()`的返回值

`wait()`返回：

- 成功：返回被回收的子进程PID
- 失败：返回-1

如果传入：

```c
wait(NULL);
```

父进程只关心子进程是否结束，不关心它的退出状态。

### 9.`waitpid()`：等待指定子进程

`wait()`可以等待任意一个子进程。

#### 1.函数原型

```c
#include <sys/types.h>
#include <sys/wait.h>
pid_t waitpid(pid_t pid,int *status,int options);
```

参数：

- `pid`:指定等待哪个子进程
- `status`:获取子进程退出信息
- `options`:控制等待方式

#### 2.`pid`参数

常见取值：

| pid参数 | 含义                                     |
| ------- | ---------------------------------------- |
| 大于0   | 等待PID等于该值的子进程                  |
| -1      | 等待任意一个子进程，效果类似wait()       |
| 0       | 等待与调用进程同一个进程组中的任意子进程 |
| 小于-1  | 等待进程组ID等于该值绝对值的子进程       |

#### 3.`options`参数

常用：

- `0`：表示阻塞等待
- `WNOHANG`：表示非阻塞等待

非阻塞：

假设子进程还没有执行完：

```c
waitpid(pid, NULL, WNOHANG);
```

父进程不会一直等待，而是立即返回。

如果子进程还没有结束，返回值为0.

#### 4.`waitpid()`示例

```c
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
int main(void)
{
    pid_t pid = fork();
    if (pid < 0){
        perror("fork");
        return 1;
    }
    if (pid == 0){
        printf("子进程开始执行\n");
        sleep(3);
        printf("子进程结束\n");
        return 0;
    }
    printf("父进程等待子进程\n");
    waitpid(pid, NULL, 0);
    printf("父进程继续执行\n");
    return 0;
}
```

注意：

```
waitpid(pid, NULL, 0);
```

这里的 `pid` 是父进程通过 `fork()` 得到的子进程 PID。

所以父进程等待的就是这个指定的子进程。

#### 5.如何获取子进程的退出状态

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h
int main(void)
{
    pid_t pid = fork();
    if (pid < 0){
        perror("fork");
        return 1;
    }
    if (pid == 0){
        exit(5);
    }
    int status;
    waitpid(pid, &status, 0)
    if (WIFEXITED(status)){
        printf("子进程正常退出\n");
        printf("退出码：%d\n", WEXITSTATUS(status));
    }
    return 0;
}
```

输出：

```
子进程正常退出
退出码：5
```

这里出现两个重要宏：

**WIFEXITED(status)**

判断子进程是否正常退出。

**WEXITSTATUS(status)**

获取子进程正常退出时的退出码。

还有两个常用宏：

| 宏                  | 作用                         |
| ------------------- | ---------------------------- |
| WIFSIGNALED(status) | 判断子进程是否被信号终止     |
| WTERMSIG(status)    | 获取导致子进程终止的信号编号 |

例如：

如果子进程被 `SIGKILL` 终止，那么就不是正常调用 `return` 或 `exit()` 结束的。


### 10.僵尸进程

#### 1.什么是僵尸进程

父进程创建了一个子进程。

```
父进程
   |
   +---- 子进程
```

子进程执行完毕后退出了，但父进程没有调用：`wait()`或`waitpid()`回收它。这时子进程就可能进入僵尸状态。

**僵尸进程就是已经结束运行，但退出信息尚未被父进程回收的进程。**

注意：

僵尸进程已经不再执行代码，也不再占用正常运行所需的内存空间。

但内核仍然保留它的一些进程描述信息和退出状态，供父进程查询。

#### 2.僵尸进程是怎样产生的

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    pid_t pid = fork();
    if (pid == 0){
        printf("子进程结束\n");
        return 0;
    }
    if (pid > 0){
        printf("父进程休眠\n");
        sleep(30);
    }
    return 0;
}
```

执行过程：

```
父进程创建子进程
        |
        v
子进程执行完毕
        |
        v
子进程退出
        |
        v
父进程没有调用 wait()
        |
        v
子进程进入僵尸状态
```

在父进程休眠期间，打开另一个终端，使用：

```bash
ps -ef
```

或者：

```bash
ps -o pid,ppid,stat,cmd
```

可能看到子进程状态为：

```
Z
```

也可能显示：

```
<defunct>
```

这表示僵尸进程。

#### 3.如何解决僵尸进程

最直接的方法：

父进程调用`wait()`或`waitpid()`。

例如：

```c
pid_t pid=fork();
if(pid==0){
 return 0;
}
else if(pid>0){
 wait(NULL);
}
```

这样父进程就会回收子进程。

#### 4.孤儿进程和僵尸进程的区别

| 对比         | 孤儿进程     | 僵尸进程           |
| ------------ | ------------ | ------------------ |
| 父进程       | 已经结束     | 通常仍然存在       |
| 子进程       | 仍然运行     | 已经结束           |
| 是否正在执行 | 是           | 否                 |
| 主要原因     | 父进程先退出 | 父进程未回收子进程 |

孤儿进程：

```
原父进程退出
       |
       v
子进程继续运行
       |
       v
被其他进程（通常是 PID 1 或子收割进程）收养
```

僵尸进程：

```
子进程结束
       |
       v
父进程没有回收
       |
       v
子进程变成僵尸
```

记住：

- 孤儿进程：父亲先走了，孩子还活着。
- 僵尸进程：孩子已经结束，父亲还没处理它的退出信息。

### 11.`_exit()`：终止当前进程

#### 1.`_exit()`是什么

函数原型：

```c
#include <unistd.h>
void _exit(int status);
```

作用：**立即终止当前进程，并将退出状态交给操作系统。**

例如：

```c
_exit(0);
```

表示当前进程正常退出，退出码为0。

#### 2.`exxit()`和`_exit()`的区别

| 对比                   | exit()   | _exit()  |
| ---------------------- | -------- | -------- |
| 作用                   | 终止进程 | 终止进程 |
| 刷新标准 I/O 缓冲区    | 会       | 不会     |
| 执行注册的退出处理函数 | 会       | 不会     |
| 执行 stdio 清理        | 会       | 不会     |

什么是缓冲区？

例如：

```
printf("hello");
```

`printf()` 通常会先把数据放入标准 I/O 缓冲区，再根据缓冲策略写入终端或文件。

`exit()` 会刷新标准 I/O 缓冲区。

`_exit()` 不会执行这个标准 I/O 刷新操作。

#### 3.为什么`fork()`后常用`_exit()`

```c
#include <stdio.h>
#include <unistd.h>
int main(void)
{
    printf("hello");
    pid_t pid = fork();
    if (pid == 0){
        _exit(0);
    }
    return 0;
}
```

如果`printf("hello")`的输出仍在缓冲区里，`fork()`会让子进程继承这份缓冲区内容。

父进程正常`return`，会刷新自己的缓冲区。

子进程如果使用`exit()`，也会刷新继承的缓冲区。

结果就可能输出两次：

```
hellohello
```

而使用 `_exit()`，子进程不会刷新继承的标准 I/O 缓冲区。

因此，在子进程调用 `exec()` 失败后，通常推荐使用 `_exit()` 结束子进程，避免不必要的缓冲区刷新和退出处理。

例如：

```
execlp("ls", "ls", "-l", NULL);

perror("execlp failed");

_exit(127);
```

这里：

- `execlp()` 成功：不会继续执行后面的代码。
- `execlp()` 失败：打印错误，然后使用 `_exit(127)` 结束子进程。

注意：`_exit()` 本身不会负责回收子进程。子进程退出后，父进程仍然需要 `wait()` 或 `waitpid()`。
