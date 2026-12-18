# shell note 03

## Linux文件描述符和输入输出重定向

### 一、文件描述符

#### 1.文件

在Linux中，通常认为文件就是磁盘上的普通文件，例如：

```
hello.txt
test.c
output.txt
```

但**Linux中很多资源都可以通过文件的方式进行访问**。

例如：

| 资源     | 例子                |
| -------- | ------------------- |
| 普通文件 | /home/user/test.txt |
| 键盘     | /dev/tty            |
| 终端屏幕 | /dev/tty            |
| 管道     | pipe                |
| 套接字   | socket              |
| 设备     | /dev/null           |

这意味着**程序可以使用一套相似的接口来操作不同资源**。

例如：

- `read`:读取数据；
- `write`：写入数据；
- `close`:关闭文件描述符。

不管操作的是普通文件还是管道，都可以使用这些接口。

#### 2.文件描述符是什么

文件描述符（File Descriptor，简称 FD），本质上是一个非负整数。

它是进程用来访问已经打开的文件或其他I/O资源的编号。

例如：

```c
int fd=open("hello.txt",O_RDONLY);
```

假设`open()`返回：

```c
fd=3;
```

这说明当前进程获得了一个编号为3的文件描述符。之后就可以使用这个编号来操作文件：

```c
char buffer[100];
read(fd,buffer,sizeof(buffer));
close(fd);
```

注意：

**文件描述符不是文件本身，而是一个用于访问文件或I/O资源的编号**。

#### 3.文件描述符属于谁

文件描述符**属于进程**。

例如：

```c
int fd=open("hello.txt",O_RDONLY);
```

进程调用`open()`后，内核会为这个进程分配一个描述符。如果进程退出，内核会自动关闭该进程尚未关闭的文件描述符。

### 二、三个标准文件描述符

Linux规定，每个正常启动的进程通常都会有三个标准文件描述符。

| 文件描述符 | 宏定义        | 名称   | 默认用途 |
| ---------- | ------------- | ------ | -------- |
| 0          | STDIN_FILENO  | stdin  | 标准输入 |
| 1          | STDOUT_FILENO | stdout | 标准输出 |
| 2          | STDERR_FILENO | stderr | 标准错误 |

这三个宏定义来自：

```c
#include <unistd.h>
```

#### 1.标准输入`stdin`(0)

标准输入就是程序默认从哪里读取数据。通常是键盘。

例如：

```bash
cat
```

执行之后，你可以在终端输入：

```
hello
```

然后按 Ctrl+D 结束输入。

`cat` 会读取标准输入，再把读取到的内容写入标准输出。

程序内部可以理解为：

```c
char buffer[1024];
ssize_t n=read(STDIN_FILENO,buffer,sizeof(buffer));
```

这里`STDIN_FILENO`等价于`0`。

因此：

```c
read(0,buffer,sizeof(buffer));
```

就是从标准输入读取数据。

#### 2.标准输出`stdout`(1)

标准输出就是程序正常输出数据的地方。通常是终端屏幕。

例如：

```bash
echo hello
```

输出：

```
hello
```

在C语言中：

```c
printf("hello\n");
```

通常就是向标准输出写入内容。

从底层理解，可以使用：

```c
write(STDOUT_FILENO,"hello\n",6);
```

其中，`STDOUT_FILENO`等价于`1`。

#### 3.标准错误`stderr`(2)

标准错误是专门用来输出错误信息的。

例如：

```bash
ls not_exist
```

终端可能显示：

```
ls: cannot access 'not_exist': No such file or directory
```

这类错误信息通常写入标准错误。

C语言中：

```c
fprintf(stderr,"发生错误\n");
```

也可以使用：

```c
write(STDERR_FILENO,"发生错误\n",16);
```

注意：标准输出和标准错误默认都显示在终端上，但它们是两个不同的文件描述符。

**为什么需要分开**

因为希望：

1. 正常结果保存到一个文件；
2. 错误信息仍然显示在终端。

### 三、什么是输入输出重定向

先看一个命令：

```bash
ls
```

默认情况下：

```
ls 命令
   |
   v
标准输出（1）
   |
   v
终端屏幕
```

所以你能在终端看到目录内容。

现在执行：

```bash
ls > output.txt
```

结果发生了变化：

```
ls 命令
   |
   v
标准输出（1）
   |
   v
output.txt
```

原来输出到终端的数据，现在写入文件。

这就是**输出重定向**。

所谓重定向，就是**改变标准输入、标准输出或标准错误原本连接的对象**。

例如：

| 命令                         | 作用                         |
| ---------------------------- | ---------------------------- |
| ls > output.txt              | 标准输出写入文件，覆盖原内容 |
| ls >> output.txt             | 标准输出追加到文件末尾       |
| cat < input.txt              | 从文件读取标准输入           |
| ls 2> error.txt              | 标准错误写入文件             |
| ls > output.txt 2> error.txt | 正常输出和错误输出分别保存   |

注意：这些符号并不是由 `ls` 自己处理的，而是由 Shell 解析和执行的。

### 四、`open()`函数

`open()`用于打开文件。

它的函数声明：

```c
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
int open(const char *pathname,int flags,...);
```

#### 1.`pathname`

表示文件路径。

例如：

```c
open("output.txt", ...);
```

打开当前目录下的`output.txt`。

也可以写：

```c
open("/home/user/output.txt",...);
```

表示打开指定路径的文件。

#### 2.`flags`

表示打开文件的方式。

常见的标志：

| 标志     | 作用                     |
| -------- | ------------------------ |
| O_RDONLY | 只读                     |
| O_WRONLY | 只写                     |
| O_RDWR   | 读写                     |
| O_CREAT  | 文件不存在时创建         |
| O_TRUNC  | 清空已有文件内容         |
| O_APPEND | 每次写入都追加到文件末尾 |

这些标志可以使用`|`组合。

例如：

```c
O_WRONLY | O_CREAT | O_TRUNC
```

意思是：

1. 以只写方式打开。
2. 文件不存在就创建。
3. 文件存在就清空原来的内容。

再看一个例子：

```c
O_WRONLY | O_CREAT | O_APPEND
```

意思是：

1. 以只写方式打开。
2. 文件不存在就创建。
3. 文件存在就保留原内容，并在末尾追加。

#### 3.文件权限

当使用 `O_CREAT` 创建文件时，需要提供文件权限。

例如：

```c
0644
```

表示：

| 用户       | 权限   | 数值 |
| ---------- | ------ | ---- |
| 文件所有者 | 读、写 | 6    |
| 所属用户组 | 读     | 4    |
| 其他用户   | 读     | 4    |

因此：

```c
0644
```

对应：

```
rw-r--r--
```

注意：实际创建权限还会受到进程`umaxk`的影响。

#### 4.`open()`返回值

```c
int fd = open("output.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
```

有两种情况：

成功：

```c
fd = 3;
```

失败：

```c
fd = -1;
```

所以必须检查：

```c
if (fd == -1){
    perror("open");
    return 1;
}
```

`perror()` 会输出对应的错误原因。

#### 5.完整示例

```c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
int main(void)
{
    int fd = open("output.txt",
                  O_WRONLY | O_CREAT | O_TRUNC,
                  0644);
    if (fd == -1){
        perror("open");
        return 1;
    }
    close(fd);
    return 0;
}
```

编译：

```bash
gcc -Wall -Wextra -std=c11 test.c -o test
```

运行：

```bash
./test
```

会在当前目录创建：

```
output.txt
```

### 五、`close()`函数