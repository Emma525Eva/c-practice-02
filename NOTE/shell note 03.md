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

`close()`用来关闭文件描述符。

函数声明：

```c
#include <unistd.h>
int close(int fd);
```

参数：

- `fd`：需要关闭的文件描述符。

返回值：

- `0`：成功；
- `-1`：失败。

例如：

```c
int fd=open("test.txt",O_RDONLY);
if(fd==-1){
 perror("open");
 return 1;
}
close(fd);
```

为什么需要关闭：

因为文件描述符是进程持有的资源。

如果一直打开文件却不关闭，可能造成：

- 文件描述符耗尽；
- 资源无法及时释放；
- 长时间运行的程序出现资源泄漏。

所以：**打开文件后，如果不再需要使用，就应该关闭对应的文件描述符**。

### 六、`read()`函数

**`read()`用于从文件描述符读取数据。**

函数声明：

```c
#include <unistd.h>
ssize_t read(int fd,void *buf,size_t count);
```

参数：

- `fd`:从哪个文件描述符读取；
- `buf`:数据保存到哪里；
- `count`:最多读取多少字节。

返回值：

- 大于0：实际读取到的字节数；
- 等于0：到达文件末尾（EOF）；
- 等于-1：读取出错。

#### 1.理解三个参数

例如：

```c
char buffer[100];
ssize_t n=read(0,buffer,sizeof(buffer));
```

- `0`：表示从标准输入读取；
- `buffer`：表示将读取到的数据放进`buffer`数组；
- `sizeof(bufffer)`：表示最多读取100个字节。

#### 2.完整示例：从文件读取内容

先创建一个文件：

```bash
echo hello > input.txt
```

> `echo`：Shell的输出命令，把后面的内容原样输出；
>
> `hello`：要输出的文本；
>
> `>`：输出重定向符号，把本来要显示在终端的内容，写入文件；
>
> `input.txt`：目标文件名。

然后：

```c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
int main(void)
{
 int fd=open("input.txt",O_RDONLY);
 if(fd==-1){
  perror("open");
  return 1;
 }
 char buffer[100];
 ssize_t n=read(fd,buffer,sizeof(buffer));
 if(n==-1){
  perror("read");
  close(fd);
  return 1;
 }
 write(STDOUT_FILENO,buffer,(size_-t)n);
 close(fd);
 return 0;
}
```

输出：

```
hello
```

### 七、`write()`函数

**`write()`用于向文件描述符写入数据。**

函数声明：

```c
#include <unistd.h>
ssize_t write(int fd,const void *buf,size_t count);
```

参数：

- `fd`:向哪个文件描述符写入；
- `buf`:要写入的 数据；
- `count`:希望写入多少字节。

返回值：

- 大于0：实际写入的字节数；
- 等于-1：写入出错；
- 可能小于`count`：发生部分写入。

例如：

```c
write(1,"hello\n",6);
```

表示：向文件描述符`1`写入6个字节。

**完整示例：向文件写入内容**

```c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
int main(void)
{
 int fd=open("output.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
 if(fd==-1){
  perror("open");
  return 1;
 }
 const char message[]="Hello Linux!\n";
 ssize_t n=write(fd,message,sizeof(message)-1);
 if(n==-1){
  perror("write");
  close(fd);
  return 1;
 }
 close(fd);
 return 0;
}
```

运行后：

```bash
cat output.txt
```

结果：

```
Hello Linux!
```

注意：

```c
sizeof(message) - 1
```

是因为字符串数组最后还有一个字符串结束符 `'\0'`，不需要把它写入文本文件。

### 八、`dup()`函数

**`dup()`用于复制一个已经打开的文件描述符。**

函数声明：

```c
#include <unistd.h>
int dup(int oldfd);
```

参数：

- `oldfd`：表示要复制的文件描述符。

返回值：

- 成功：返回一个新的文件描述符；
- 失败：返回`-1`。

例如：

```c
int fd = open("test.txt", O_RDONLY);
int newfd = dup(fd);
```

假设：

```
fd = 3
newfd = 4
```

两个文件描述符指向同一个打开文件描述，因此共享文件偏移量和文件状态标志。

也就是说：

```
read(fd, buffer, 10);
```

和：

```
read(newfd, buffer, 10);
```

操作的是同一个打开文件描述。因此它们共享文件偏移量。

假设，第一次通过 `fd` 读取 10 个字节。第二次通过 `newfd` 读取时，通常会从第 11 个字节的位置继续读取。

注意：`dup()` 返回的是当前可用的最小文件描述符编号。

### 九、`dup2()`函数

函数声明：

```c
#include <unistd.h>
int dup2(int oldfd,int newfd);
```

参数：

- `oldfd`:原来的文件描述符；
- `newfd`:希望替换成的文件描述符。

返回值：

- 成功：返回`newfd`；
- 失败：返回`-1`。

#### 1.`dup2()`到底做了什么

假设：

```c
int fd = open("output.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
```

```
fd = 3
```

现在执行：

```c
dup2(fd, STDOUT_FILENO);
```

等价于：

```c
dup2(3, 1);
```

它的意思是：

**让文件描述符 1 也指向文件描述符 3 所指向的打开文件描述。**

原来的文件描述符 `1` 会先被关闭，然后再复制。

此时：

```c
write(1, "hello\n", 6);
```

虽然写入的是文件描述符 `1`，但它已经指向 `output.txt`。

所以数据进入文件，而不是终端。

#### 2.为什么还需要`close(fd)`

```c
int fd = open("output.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
if (fd == -1){
    perror("open");
    return 1;
}
dup2(fd, STDOUT_FILENO);
close(fd);
```

第一步：

```c
int fd = open(...);
```

打开文件，获得文件描述符。假设：

```
fd = 3
```

第二步：

```c
dup2(fd, STDOUT_FILENO);
```

让标准输出 `1` 指向这个文件。

第三步：

```c
close(fd);
```

关闭原来的文件描述符 `3`。但是文件描述符 `1` 仍然指向该文件，因此仍然可以继续写入。

例如：

```c
printf("hello\n");
```

或者：

```c
write(STDOUT_FILENO, "hello\n", 6);
```

都会写入 `output.txt`。

注意：`dup2()` 本身不会复制文件内容，它只是复制文件描述符的引用关系。

另外，`dup2(fd, fd)` 是特殊情况：不会关闭它，也不会产生新的描述符。

### 十、Shell 中的四种重定向

#### 1.`>` 覆盖输出重定向

命令：

```bash
ls > output.txt
```

含义：

将 `ls` 的标准输出写入 `output.txt`。

如果文件原来有内容，会清空原内容。

底层实现思路：

```c
int fd = open("output.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
if (fd == -1){
    perror("open");
    exit(1);
}
dup2(fd, STDOUT_FILENO);
close(fd);
```

然后执行 `ls` 对应的程序。

需要注意执行顺序：

```
1. 创建子进程
2. 子进程打开 output.txt
3. 子进程使用 dup2() 修改标准输出
4. 子进程关闭多余的文件描述符
5. 子进程调用 exec() 执行 ls
6. ls 的输出进入 output.txt
```

为什么要在子进程中做？

因为不希望 Shell 自己的标准输出被永久修改。

#### 2.`>>`追加输出重定向

命令：

```bash
ls >> output.txt
```

与`>`区别：

- `>`:覆盖原内容；
- `>>`:保留原内容，追加到末尾。

底层：

```c
int fd = open("output.txt", O_WRONLY | O_CREAT | O_APPEND,0644);
```

关键区别是：

```
O_TRUNC
```

和：

```
O_APPEND
```

前者清空文件，后者追加内容。

然后同样执行：

```c
dup2(fd, STDOUT_FILENO);
close(fd);
```

#### 3.`<`输入重定向

命令：

```bash
cat < input.txt
```

意思是：原来`cat`从键盘读取数据，现在改为从`input.txt`读取数据。

底层：

```c
int fd = open("input.txt", O_RDONLY);
if (fd == -1){
    perror("open");
    exit(1);
}
dup2(fd, STDIN_FILENO);
close(fd);
```

现在：

```c
read(0, buffer, sizeof(buffer));
```

实际读取的就是 `input.txt` 的内容。

#### 4.`2>` 错误输出重定向

命令：

```bash
ls not_exist 2> error.txt
```

意思是：将错误信息写入`error.txt`。

正常输出仍然去终端。

底层：

```c
int fd = open("error.txt",O_WRONLY | O_CREAT | O_TRUNC,0644);
if (fd == -1){
    perror("open");
    exit(1);
}
dup2(fd, STDERR_FILENO);
close(fd);
```

此时：

```c
fprintf(stderr, "发生错误\n");
```

会进入 `error.txt`。
