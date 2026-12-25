# shell note 08

## Linux终端控制

### 一、TTY

#### 1. TTY 的概念

TTY 是 Teletypewriter（电传打字机）的缩写。

早期计算机通过类似打字机的设备与计算机交互。后来，虽然设备变成了键盘、显示器，但 Linux 仍然保留了 TTY 这个概念。

在 Linux 中，TTY 可以理解为：

**一种终端设备，负责连接用户的输入和程序的输出。**

例如：

```
键盘输入
    |
    v
  TTY 终端
    |
    v
  Shell
    |
    v
  执行命令
    |
    v
  TTY 终端
    |
    v
  屏幕显示
```

假设打开 Ubuntu 终端：

```bash
emma@ubuntu:~$ ls
```

这里：

- 键盘输入 `ls`。
- TTY 接收键盘输入。
- Shell 读取输入。
- Shell 创建子进程。
- 子进程执行 `ls`。
- `ls` 将结果输出到终端。

TTY 就是 Shell 与用户交互的重要媒介。

#### 2. Linux 中的终端设备

**Linux 将很多设备抽象成文件**。终端设备也不例外。

常见的终端设备路径：

```bash
/dev/tty
/dev/pts/0
/dev/pts/1
/dev/tty1
/dev/tty2
```

它们分别是什么？

| 设备         | 含义               |
| ------------ | ------------------ |
| `/dev/tty`   | 当前进程的控制终端 |
| `/dev/pts/0` | 一个伪终端设备     |
| `/dev/pts/1` | 另一个伪终端设备   |
| `/dev/tty1`  | Linux 虚拟终端之一 |
| `/dev/tty2`  | Linux 虚拟终端之一 |

这里重点理解：

**`/dev/pts/0`** **是什么？**

在 Ubuntu 图形桌面中打开一个终端窗口时，通常会创建一个伪终端（PTY）。

PTY 全称：

```
Pseudo Terminal
```

伪终端由两个部分组成：

```
主设备（PTY Master）
        |
        |
        v
从设备（PTY Slave）
        |
        |
        v
Shell
```

可以简单理解为：

- Master 端由终端模拟器管理。
- Slave 端表现得像一个真正的终端设备，Shell 通过它进行输入输出。

查看当前终端：

```bash
tty
```

可能得到：

```
/dev/pts/0
```

这表示当前 Shell 使用的终端设备是 `/dev/pts/0`。

再执行：

```bash
ls -l /dev/pts/
```

可以查看伪终端设备。

#### 3. TTY 对 Shell 有什么作用

TTY 不只是负责显示文字。它还负责终端输入处理，例如：

- Ctrl+C
- Ctrl+Z
- Ctrl+D
- 回显输入字符
- 前台进程组控制

例如：

```bash
sleep 100
```

按下：

```
Ctrl+C
```

终端驱动会识别这个特殊控制字符，并向当前终端的前台进程组发送 `SIGINT` 信号。

注意：**通常不是 Shell 主动捕获 Ctrl+C，然后再自己决定给哪个程序发送信号，而是终端驱动根据前台进程组完成信号发送。**

这就是 TTY 与进程管理之间的重要联系。

### 二、终端设备（Terminal Device）

#### 1. 什么是终端设备

终端设备是**进程与用户交互的设备**。

例如：

```
键盘
  |
  v
终端设备
  |
  v
Shell
  |
  v
程序
  |
  v
终端设备
  |
  v
显示器
```

在 Linux 中，**终端设备具有文件描述符**。

| 文件描述符 | 名称   | 默认用途 |
| ---------- | ------ | -------- |
| 0          | stdin  | 标准输入 |
| 1          | stdout | 标准输出 |
| 2          | stderr | 标准错误 |

例如：

```c
printf("Hello Linux\n");
```

本质上是向标准输出写入内容。

如果标准输出连接到终端，那么文字就显示在终端窗口中。

#### 2. 终端设备与普通文件的区别

普通文件：

```bash
cat test.txt
```

程序读取文件内容。

终端设备：

```bash
read input
```

程序可以从终端读取用户输入。

更重要的是，终端设备具有特殊的控制能力。

例如：

- 管理前台进程组。
- 产生终端信号。
- 管理终端输入模式。

因此，终端设备不是普通文件。

### 三、进程组（Process Group）

#### 1. 什么是进程组？

**进程组：将多个相关进程组织在一起形成的集合。**

每个进程都属于一个进程组。

每个进程组都有一个进程组 ID：

```c
PGID
```

PGID 通常等于该进程组组长进程的 PID。

例如：

```
Shell
 PID = 1000

    |
    | fork()
    |
    v

进程 A
 PID = 1001
 PGID = 1001

    |
    | fork()
    |
    v

进程 B
 PID = 1002
 PGID = 1001
```

这里：

- 进程 A 和进程 B 属于同一个进程组。
- 它们的 PGID 都是 1001。
- 进程 A 是这个进程组的组长。

注意：**进程组组长退出，并不意味着整个进程组自动消失。只要还有进程属于该进程组，进程组就仍然存在。**

#### 2. 为什么需要进程组？

假设执行：

```bash
sleep 100
```

Shell 创建了一个子进程。

此时比较简单。但是，如果执行：

```bash
ls | grep txt | wc -l
```

Shell 需要创建三个进程：

```
Shell
  |
  +------ ls
  |
  +------ grep
  |
  +------ wc
```

这三个进程共同组成一个管道任务。

如果按下 Ctrl+C，应该终止整个管道，而不只是终止其中一个进程。

因此，Shell 可以将这三个进程放入同一个进程组：

```
Shell
 PID=1000
 PGID=1000
   |
   |
   +----------------------+
   |                      |
   v                      v

ls                    grep                 wc
PID=1001              PID=1002             PID=1003
PGID=1001             PGID=1001            PGID=1001
```

这样就可以通过进程组统一管理它们。

#### 3. 如何查看进程组？

执行：

```bash
ps -o pid,ppid,pgid,sid,stat,cmd
```

输出可能类似：

```
 PID  PPID  PGID  SID STAT CMD
1000   900  1000  1000 Ss   bash
1001  1000  1001  1000 S    sleep 100
```

各列含义：

| 字段 | 含义      |
| ---- | --------- |
| PID  | 进程 ID   |
| PPID | 父进程 ID |
| PGID | 进程组 ID |
| SID  | 会话 ID   |
| STAT | 进程状态  |
| CMD  | 执行命令  |

#### 4. 获取进程组 ID：getpgid()

函数原型：

```c
#include <sys/types.h>
#include <unistd.h>
pid_t getpgid(pid_t pid);
```

作用：**获取指定进程的进程组 ID。**

例如：

```c
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    pid_t pid = getpid();

    pid_t pgid = getpgid(pid);

    printf("PID = %d\n", pid);
    printf("PGID = %d\n", pgid);

    return 0;
}
```

可能输出：

```
PID = 1234
PGID = 1234
```

参数：

```c
getpgid(pid);
```

其中：

- `pid`：要查询的进程 PID。
- `pid = 0`：表示查询当前进程。

#### 5. 设置进程组：setpgid()

函数：

```c
#include <sys/types.h>
#include <unistd.h>
int setpgid(pid_t pid, pid_t pgid);
```

作用：**将指定进程移动到指定进程组，必要时创建新的进程组。**

例如：

```c
setpgid(0, 0);
```

表示：将当前进程设置为一个新进程组的组长。

为什么？

因为：

- 第一个 0 表示当前进程。
- 第二个 0 表示以当前进程 PID 作为 PGID。

例如：

```c
pid_t pid = getpid();
setpgid(0, 0);
```

假设：

```
PID = 2000
```

调用后：

```
PID = 2000
PGID = 2000
```

注意：`setpgid()` 有调用时机和父子关系方面的限制。对于 Shell，通常在父子进程两侧都进行适当设置，以减少调度竞争造成的问题。

### 四、会话（Session）

#### 1. 什么是会话？

**一个 Session 可以包含多个进程组。**

例如：打开一个 Ubuntu 终端窗口,终端启动 Bash,Bash 又启动了很多程序。

这些程序通常都属于 Bash 所在的 Session。

一个 Session 可以有：

- 一个或多个进程组。
- 一个控制终端（如果该会话拥有控制终端）。

#### 2. Session ID（SID）

每个会话都有一个 Session ID。

**通常 SID 等于创建该会话的会话首领（Session Leader）的 PID。**

可以通过：

```bash
ps -o pid,ppid,pgid,sid,cmd
```

查看。

#### 3. 获取 Session ID：getsid()

函数原型：

```c
#include <sys/types.h>
#include <unistd.h>
pid_t getsid(pid_t pid);
```

作用：**获取指定进程所属的 Session ID。**

示例：

```c
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("PID = %d\n", getpid());

    printf("SID = %d\n", getsid(0));

    return 0;
}
```

其中：

```c
getsid(0);
```

表示获取当前进程的 Session ID。

#### 4. 创建新会话：setsid()

函数原型：

```c
#include <sys/types.h>
#include <unistd.h>
pid_t setsid(void);
```

作用：**创建一个新的 Session，并使调用进程成为新会话的会话首领**。

调用成功后：

- 当前进程成为新 Session 的会话首领。
- 当前进程成为新进程组的组长。
- 新进程组的 PGID 等于当前进程 PID。
- 新会话没有控制终端。

例如：

```c
setsid();
```

假设：

```
PID = 3000
```

调用后：

```
PID = 3000
PGID = 3000
SID = 3000
```

为什么需要它？

它常用于**创建守护进程（Daemon）**。

例如：

```
Web服务器
后台服务
系统服务
```

这些程序通常不需要依赖用户打开的终端。

注意：如果当前进程已经是进程组组长，调用 `setsid()` 会失败。因此实际创建守护进程时，常见做法是先 `fork()`，由子进程调用 `setsid()`。

### 五、前台进程组（Foreground Process Group）

#### 1. 什么是前台进程组

一个终端可以有多个进程组，但**同一时刻只能有一个前台进程组。**

前台进程组就是：**当前拥有终端交互控制权的进程组。**

例如：在 Shell 中执行：

```bash
sleep 100
```

此时：

```
终端
  |
  v
Shell
  |
  | 创建子进程
  v
sleep
```

Shell 将 `sleep` 所在的进程组设置为前台进程组。

此时：

```
前台进程组：sleep
后台进程组：Shell 所在的进程组
```

为什么要这样做？

因为终端需要知道：

- 谁可以读取终端输入？
- Ctrl+C 应该发给谁？
- Ctrl+Z 应该发给谁？

这些问题都由前台进程组机制解决。

#### 2. 前台与后台的区别

假设：

```bash
sleep 100
```

这属于前台运行。

**Shell 会等待这个任务完成或停止，然后重新显示提示符**。

而：

```bash
sleep 100 &
```

这属于后台运行。

**Shell 不会一直等待它结束，而是可以继续接受新的命令**。

注意：后台进程并不意味着它完全不能输出内容。

后台进程可以向终端输出文字，但如果它尝试从控制终端读取输入，通常会收到 `SIGTTIN`，导致停止。

### 六、tcgetpgrp()：获取终端的前台进程组

#### 1. 函数原型

```c
#include <unistd.h>
pid_t tcgetpgrp(int fd);
```

作用：**获取指定终端当前的前台进程组 ID**。

参数：

- `fd`:是终端设备对应的文件描述符。

例如：

```c
int fd = STDIN_FILENO;
```

这里：

```c
STDIN_FILENO
```

等于：

```c
0
```

也就是标准输入。

如果标准输入连接到了终端，就可以通过它获取前台进程组。

#### 2. 示例

```c
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    pid_t pgid = tcgetpgrp(STDIN_FILENO);

    printf("Foreground PGID = %d\n", pgid);

    return 0;
}
```

可能输出：

```
Foreground PGID = 4000
```

这表示：当前终端的前台进程组 ID 是 4000。

#### 3. 为什么 Shell 需要它？

Shell 需要判断：当前自己是不是终端的前台进程组。

例如：

```c
getpgrp() == tcgetpgrp(STDIN_FILENO)
```

其中：

```c
getpgrp()
```

获取当前进程的 PGID。

如果两者相等，说明当前进程组就是终端的前台进程组。

这对 Shell 启动时的终端控制权检查非常重要。

### 七、tcsetpgrp()：设置终端的前台进程组

#### 1. 函数原型

```c
#include <unistd.h>
int tcsetpgrp(int fd, pid_t pgrp);
```

作用：**将指定进程组设置为终端的前台进程组。**

参数：

- `fd`:终端文件描述符
- `pgrp`:要设置为前台的进程组 ID

返回值：

- 成功：0。
- 失败：-1。

#### 2. 为什么需要这个函数？

假设用户执行：

```bash
sleep 100
```

Shell 创建了子进程。

子进程属于一个新的进程组：

```
Shell PGID = 5000
sleep PGID = 5001
```

最开始：

```
前台进程组 = 5000
```

因为 Shell 正在控制终端。

当 Shell 准备让 `sleep` 前台运行时，需要调用：

```c
tcsetpgrp(STDIN_FILENO, 5001);
```

此时：

```
前台进程组 = 5001
```

当 `sleep` 运行完成之后，Shell 需要重新取得终端控制权：

```c
tcsetpgrp(STDIN_FILENO, 5000);
```

此时：

```
前台进程组 = 5000
```

### 八、isatty()：判断文件描述符是否连接到终端

#### 1. 函数原型

```c
#include <unistd.h>
int isatty(int fd);
```

作用：**判断指定文件描述符是否连接到终端设备。**

返回值：

- 1：是终端。
- 0：不是终端。

#### 2. 为什么需要它

看下面两个命令：

```bash
./myshell
```

以及：

```bash
./myshell < input.txt
```

第一种：

Shell 从终端读取用户输入。

第二种：

Shell 从文件读取输入。

它们的标准输入虽然都是文件描述符 0，但连接的对象不同。

因此不能认为：

```
STDIN_FILENO
```

一定代表终端。

这时就需要：

```c
isatty(STDIN_FILENO)
```

#### 3. 示例代码

```c
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    if (isatty(STDIN_FILENO))
    {
        printf("标准输入连接到终端\n");
    }
    else
    {
        printf("标准输入不是终端\n");
    }

    return 0;
}
```

测试：

```bash
gcc test.c -o test
```

执行：

```b
./test
```

输出：

```
标准输入连接到终端
```

再执行：

```b
./test < /etc/passwd
```

输出：

```
标准输入不是终端
```

#### 4. Shell 为什么需要 isatty()？

因为交互式 Shell 和非交互式 Shell 的行为不同。

例如：交互式：

```bash
./myshell
```

需要：

- 显示提示符。
- 接收用户命令。
- 支持 Ctrl+C。
- 支持 Ctrl+Z。
- 支持前后台任务控制。

非交互式：

```bash
./myshell < commands.txt
```

通常只需要读取命令并执行，不需要显示交互提示符。

所以可以这样判断：

```c
int interactive = isatty(STDIN_FILENO);
```

### 九、Ctrl+C 和 Ctrl+Z 如何工作

#### 1. Ctrl+C：发送 SIGINT

当运行：

```b
sleep 100
```

终端前台进程组是：

```
sleep 所在的进程组
```

当按下：

```
Ctrl+C
```

终端驱动会向前台进程组发送：

```
SIGINT
```

示意：

```
键盘按下 Ctrl+C
|
v
TTY 识别特殊控制字符
|
v
发送 SIGINT
|
v
前台进程组
组内进程接收 SIGINT
```

如果程序没有特殊处理 `SIGINT`，通常会终止。

注意：终端产生信号的行为受终端属性影响，例如 `ISIG` 标志。关闭该标志后，Ctrl+C 不一定会自动产生 `SIGINT`。

#### 2. Ctrl+Z：发送 SIGTSTP

执行：

```bash
sleep 100
```

按下：

```
Ctrl+Z
```

终端驱动向前台进程组发送：

```
SIGTSTP
```

这个信号通常会让进程暂停。

暂停不等于退出！

进程还存在，只是暂时停止执行。

例如：

```bash
sleep 100
^Z
[1]+ Stopped sleep 100
```

之后可以使用：

```bash
fg
```

让它重新回到前台。也可以使用：

```bash
bg
```

让它在后台继续运行。

这里就涉及 Shell 的作业控制（Job Control）。

#### 3. Shell 为什么不能简单地等待子进程？

假设编写：

```c
pid_t pid = fork();

if (pid == 0)
{
    execvp("sleep", argv);
}
else
{
    waitpid(pid, NULL, 0);
}
```

这段代码只能实现简单的前台等待。

但是它还缺少：

- 进程组管理。
- 终端前台进程组切换。
- 停止状态检测。
- 后台任务管理。
- Shell 终端控制权恢复。

例如，子进程因为 Ctrl+Z 停止时，如果父进程没有正确使用 `waitpid()` 的选项检测停止状态，就无法正确处理作业控制。