# ls note 08

#### 1.根据文件后缀名判断颜色

```c
// 根据文件后缀名判断颜色
const char *get_extension_color(const char *filename)
{
    // 找到文件名中最后一个点
    const char *dot = strrchr(filename, '.');
    // 没有后缀名
    if(dot == NULL)
        return "\033[0m";
    // C语言文件和头文件：青色
    if(strcmp(dot, ".c") == 0 ||
       strcmp(dot, ".h") == 0)
        return "\033[36m";
    // Python文件：绿色
    if(strcmp(dot, ".py") == 0)
        return "\033[32m";
    // 图片文件：紫色
    if(strcmp(dot, ".png") == 0 ||
       strcmp(dot, ".jpg") == 0 ||
       strcmp(dot, ".jpeg") == 0)
        return "\033[35m";
    // 压缩文件：红色
    if(strcmp(dot, ".zip") == 0)
        return "\033[31m";

    // 文本文件：黄色
    if(strcmp(dot, ".txt") == 0 ||
       strcmp(dot, ".md") == 0)
        return "\033[33m";
    // 其他文件：默认颜色
    return "\033[0m";
}
```

**1.`strrchr()`：从字符串末尾向前查找指定字符。**

例如：

```c
const char *filename = "photo.png";
const char *dot = strrchr(filename, '.');
```

dot指向的位置：`.png`

> 它指向最后一个点，而不是复制出一个新的字符串。

因此：

```c
strcmp(dot, ".png") == 0
```

就可以判断文件是不是 PNG 图片。

这里的 `== 0` 表示两个字符串相同。

> `.tar.gz`是Linux 常见的压缩包，`.tar`（打包）：把多个文件、文件夹拼成一个整体包，本身不压缩；`.gz`（gzip压缩）：再用gzip算法对这个tar包进行压缩，减小体积；也常简写为`.tgz`
>
> ```c
> backup.tar.gz
> ```
>
> 希望指针直接指向 `.tar.gz`，这样就可以比较：
>
> ```c
> strcmp(filename + strlen(filename) - 7, ".tar.gz")
> ```
>
> 这里的 `+` 是指针移动，不是拼接字符串。
>
> 1. `filename`：找到字符串开头。
> 2. `strlen(filename)`：计算字符串长度。
> 3. `- 7`：从末尾往前退 7 个字符。
> 4. 最终指向 `.tar.gz` 的开头。

#### 2.权限

1.已经实现的 `-l` 参数，可以显示文件权限，例如：

```
-rwxr-xr-x
drwxr-xr-x
-rw-r--r--
```

这些权限中：

- `r`：读取权限（read）
- `w`：写入权限（write）
- `x`：执行权限（execute）
- `-`：没有对应权限

2.Linux 还有三种特殊权限：

| 特殊权限   | 含义                                                         | 对应宏    |
| ---------- | ------------------------------------------------------------ | --------- |
| setuid     | 执行程序时使用文件所有者的有效用户身份                       | `S_ISUID` |
| setgid     | 执行程序时使用文件所属组的有效组身份；目录上还有继承组的作用 | `S_ISGID` |
| sticky bit | 限制目录中谁可以删除或重命名文件                             | `S_ISVTX` |

3.原来的 `get_permissions()` 函数中这三行：

```c
permissions[3]=(mode & S_IXUSR)?'x':'-';
permissions[6]=(mode & S_IXGRP)?'x':'-';
permissions[9]=(mode & S_IXOTH)?'x':'-';
```

这三行分别负责：

| 数组位置         | 权限对象   | 当前功能          |
| ---------------- | ---------- | ----------------- |
| `permissions[3]` | 文件所有者 | 只显示 `x` 或 `-` |
| `permissions[6]` | 所属组     | 只显示 `x` 或 `-` |
| `permissions[9]` | 其他用户   | 只显示 `x` 或 `-` |

4.三个宏：

```c
S_ISUID   // setuid
S_ISGID   // setgid
S_ISVTX   // sticky bit
```

它们都是 Linux 文件权限中的特殊标志位。

找到：

```c
permissions[3]=(mode & S_IXUSR)?'x':'-';
```

替换为：

```c
if(mode & S_ISUID)
    permissions[3]=(mode & S_IXUSR)?'s':'S';
else
    permissions[3]=(mode & S_IXUSR)?'x':'-';
```

解释：

- 有 setuid，并且有执行权限：`s`
- 有 setuid，但是没有执行权限：`S`
- 没有 setuid，但是有执行权限：`x`
- 两者都没有：`-`


  #### 3.获取用户名和组名

```c
struct passwd *user=getpwuid(file->st.st_uid);
struct group *group=getgrgid(file->st.st_gid);
// 保存用户名和组名
char username_buffer[32];
char groupname_buffer[32];
const char *username;
const char *groupname;
// 获取用户名，如果不存在则显示 UID 数字
if(user != NULL)
{
    username=user->pw_name;
}
else
{
    snprintf(username_buffer,sizeof(username_buffer),"%u",
             (unsigned int)file->st.st_uid);
    username=username_buffer;
}
// 获取组名，如果不存在则显示 GID 数字
if(group != NULL)
{
    groupname=group->gr_name;
}
else
{
    snprintf(groupname_buffer,sizeof(groupname_buffer),"%u",
             (unsigned int)file->st.st_gid);
    groupname=groupname_buffer;
}
```

```c
snprintf(username_buffer,sizeof(username_buffer),"%u",
         (unsigned int)file->st.st_uid);
```

就把 UID 转换成字符串。

> snprintf是安全版格式化输出函数，作用：把数字，变量按格式拼成字符串，存到指定的字符数组里，而不是打印到屏幕上。
>
> 原型：
>
> ```c
> int sprintf(char *str,size_t size,const char *format,...)
> ```
>
> 参数：
>
> - str：存放结果的缓冲区（字符数组）
>
> - size：缓冲区最大字节数（一般写sizeof(缓冲区)）
>
> - format：格式串，和printf一样
>
> - 后面是要填充的变量

- username_buffer：字符数组，用来保存结果
- sizeof(username_buffer)：限制最多写入多少，防止溢出，这就是它比sprintf安全的地方
- "%u"：按无符号十进制整数输出
- file->st.st_uid：stat结构体里的用户ID（uid），强转成unsigned int匹配%u


#### 4.mode_t

**1.什么是`mode_t`**

`mode_t`是Linux/POSIX中定义的一种数据类型，用来表示文件的类型和权限信息。

例如：

```c
struct stat st;
lstat(path,&st);
mode_t mode=st.st_mode;
```

这里：

- `st`：保存文件信息的结构体。
- `st.st_mode`：保存文件类型和权限。
- `mode`：用来接受文件的类型和权限信息。

可以简单理解为：

`mode_t`就是一个专门用来保存文件类型和权限信息的整数类型。

**2.`mode_t`里面保存了什么**

它主要包含两类信息：

1.文件类型

| 宏             | 含义               |
| -------------- | ------------------ |
| S_ISREG(mode)  | 普通文件           |
| S_ISDIR(mode)  | 目录               |
| S_ISLNK(mode)  | 符号链接（软链接） |
| S_ISCHR(mode)  | 字符设备           |
| S_ISBLK(mode)  | 块设备             |
| S_ISFIFO(mode) | FIFO管道           |
| S_ISSOCK(mode) | 套接字             |

例如：

```c
if (S_ISDIR(mode))
{
    printf("这是一个目录\n");
}
```

注意：`S_ISDIR()` 是一个宏，不是普通函数。

2.文件权限

Linux文件权限主要分为三组：

| 用户类别 | 权限       |
| -------- | ---------- |
| User     | 文件所有者 |
| Group    | 所属用户组 |
| Others   | 其他用户   |

每组有三种权限：

- r：读权限
- w：写权限
- x：执行权限

例如：

```
-rwxr-xr--
```

表示：

- 文件所有者：`rwx`
- 所属用户组：`r-x`
- 其他用户：`r--`

**3.`mode_t`如何判断权限**

可以使用位运算：

```c
if (mode & S_IRUSR){
    printf("所有者有读权限\n");
}
if (mode & S_IWUSR){
    printf("所有者有写权限\n");
}
if (mode & S_IXUSR){
    printf("所有者有执行权限\n");
}
```

这些宏的含义：

| 宏        | 含义             |
| --------- | ---------------- |
| `S_IRUSR` | 所有者读权限     |
| `S_IWUSR` | 所有者写权限     |
| `S_IXUSR` | 所有者执行权限   |
| `S_IRGRP` | 用户组读权限     |
| `S_IWGRP` | 用户组写权限     |
| `S_IXGRP` | 用户组执行权限   |
| `S_IROTH` | 其他用户读权限   |
| `S_IWOTH` | 其他用户写权限   |
| `S_IXOTH` | 其他用户执行权限 |

这里的 `&` 是按位与运算。

例如：

```
mode & S_IRUSR
```

就是检查 `mode` 中代表所有者读权限的那一位是否为 1。

**4.补充**

（1）**字符设备**

**字符设备（Character Device）** 是 Linux 中的一种特殊文件类型。它的特点是：设备通常以**字符为单位，按照数据流的方式进行读写**。

简单来说，字符设备就是让程序能够通过文件操作的方式，与硬件设备进行交互。

在 Linux 中，很多硬件设备都可以被当作文件来操作。

例如：

- 键盘
- 鼠标
- 串口设备
- 终端
- 某些传感器设备

可以像读取普通文件一样，通过 `read()` 读取字符设备的数据。

例如：

```
int fd = open("/dev/tty", O_RDONLY);

char buf[100];

read(fd, buf, sizeof(buf));

close(fd);
```

这里：

- `open()`：打开设备文件。
- `read()`：从设备读取数据。
- `close()`：关闭设备文件。

注意：这个例子只是展示接口，实际读取行为取决于设备和终端设置。

（2）**块设备**

**块设备（Block Device）是 Linux 中的一种特殊文件类型，它以固定大小的数据块为单位进行数据读写**。

常见的块设备有：

- HDD：机械硬盘
- SSD：固态硬盘
- U 盘
- SD 卡
- 虚拟磁盘

例如，你的 Ubuntu 系统安装在 SSD 上，Linux 就可以通过块设备接口访问 SSD 中的数据。

可以简单理解：

- 字符设备：像水流一样，数据以连续的数据流方式传输。
- 块设备：像一本书，可以根据位置读取或写入某一块数据。

（3）**套接字**

**套接字（Socket）是 Linux 中一种用于进程之间通信的机制。**

它可以让两个进程交换数据，即使这两个进程运行在不同的计算机上，也可以通过网络进行通信。

简单来说：

- 你在电脑上打开一个浏览器。
- 浏览器需要向服务器请求网页。
- 浏览器和服务器之间需要传输数据。
- Socket 就是实现这种通信的一种重要机制。

可以把 Socket 理解成两个程序之间的一个通信接口。

#### 5.snprintf

**1. 什么是 snprintf()？**

`snprintf()` 的作用是：

**按照指定格式，将数据写入一个字符串缓冲区，并限制最多写入的字符数量，避免缓冲区溢出。**

函数原型：

```c
int snprintf(char *str, size_t size, const char *format, ...);
```

逐个解释参数：

| 参数     | 含义                                |
| -------- | ----------------------------------- |
| `str`    | 保存结果的字符数组                  |
| `size`   | 字符数组的总容量（包括结尾的 `\0`） |
| `format` | 格式控制字符串                      |
| `...`    | 要格式化的数据                      |

**2.snprintf() 和 sprintf() 有什么区别？**

这两个函数很相似，但有一个非常重要的区别。

**sprintf()**

```c
sprintf(str, "Hello %s", "Linux");
```

`sprintf()` 不知道目标数组有多大。

如果字符串太长，可能发生缓冲区溢出。

**snprintf()**

```c
snprintf(str, sizeof(str), "Hello %s", "Linux");
```

`snprintf()` 会根据第二个参数限制写入长度。

| 对比           | sprintf | snprintf   |
| -------------- | ------- | ---------- |
| 格式化字符串   | 支持    | 支持       |
| 指定缓冲区容量 | 不支持  | 支持       |
| 限制写入长度   | 不支持  | 支持       |
| 缓冲区溢出风险 | 较高    | 更容易控制 |

**实际编程中，通常优先使用** `snprintf()`**。**

**3. snprintf() 的返回值**

这是一个很容易考到的知识点。

```c
int ret = snprintf(str, sizeof(str), "Hello Linux");
```

`snprintf()` 返回的是：

**如果空间足够，完整格式化结果需要的字符数量（不包括** `\0`**）。**

即使发生截断，返回值仍然是原本需要的字符数量。

例如：

```c
char str[6];
int ret = snprintf(str, sizeof(str), "Hello Linux");
printf("%s\n", str);
printf("%d\n", ret);
```

输出：

```c
Hello
11
```

为什么返回 11？

因为 `"Hello Linux"` 一共有 11 个字符。

虽然数组只能保存 5 个字符和一个 `\0`，但函数返回值仍然告诉你完整结果需要 11 个字符。

因此，可以通过返回值判断是否发生截断：

```c
if (ret < 0)
{
    printf("格式化失败\n");
}
else if ((size_t)ret >= sizeof(str))
{
    printf("字符串被截断\n");
}
else
{
    printf("字符串完整写入\n");
}
```

这里：

- `ret < 0`：格式化发生错误。
- `ret >= sizeof(str)`：缓冲区不够，结果被截断。
- 其他情况：格式化结果完整写入。

#### 6.**scandir()**

在 Linux C 语言中，`opendir()` 和 `readdir()` 是一组用于读取目录内容的函数，可以用`scandir()`替代它们。

`scandir()` 可以一次性读取目录中的所有条目，并且可以排序。

**1.函数原型**

```c
#include <dirent.h>
int scandir(
    const char *dirp,
    struct dirent ***namelist,
    int (*filter)(const struct dirent *),
    int (*compar)(const struct dirent **, const struct dirent **)
);
```

参数解释：

| 参数       | 含义               |
| ---------- | ------------------ |
| `dirp`     | 要读取的目录路径   |
| `namelist` | 保存目录条目的数组 |
| `filter`   | 过滤目录条目的函数 |
| `compar`   | 排序函数           |

例如：

```c
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
int main(void)
{
    struct dirent **namelist;
    int n = scandir(".", &namelist, NULL, alphasort);
    if (n < 0){
        perror("scandir");
        return 1;
    }
    for (int i = 0; i < n; i++)
    {
        printf("%s\n", namelist[i]->d_name);
        free(namelist[i]);
    }
    free(namelist);
    return 0;
}
```

这里：

- `"."` 表示当前目录。
- `NULL` 表示不进行过滤。
- `alphasort` 表示按照字母顺序排序。
- `namelist[i]->d_name` 是目录项的名称。
- 最后需要释放内存，避免内存泄漏。

**优点：** 可以直接获取所有目录项，还能排序。

**缺点：** 会一次性分配内存，如果目录很大，会占用较多内存。

```c
DIR *dir = opendir(path);
struct dirent *entry;
while ((entry = readdir(dir)) != NULL)
{
    printf("%s\n", entry->d_name);
}
closedir(dir);
```

如果改成 `scandir()`，就可以写成：

```c
struct dirent **namelist;
int n = scandir(path, &namelist, NULL, alphasort)
if (n < 0{
    perror("scandir");
    return;

for (int i = 0; i < n; i++)
{
    printf("%s\n", namelist[i]->d_name);
    free(namelist[i]);
}
free(namelist);
```

