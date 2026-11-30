# ls note 06

#### 1.时间比较函数

```c
int compare_files(const void *a,const void *b)
{
    const FileInfo *file_a=(const FileInfo *)a;
    const FileInfo *file_b=(const FileInfo *)b;
    if(file_a->st.st_mtime>file_b->st.st_mtime)
    return -1;
    if(file_a->st.st_mtime<file_b->st.st_mtime)
    return 1;
return strcmp(file_a->name,file_b->name);
}
```

假设我们有两个文件：

```
file_a
file_b
```

比较函数需要告诉 `qsort()`：这两个文件谁应该排在前面。

| 返回值          | 含义                            |
| --------------- | ------------------------------- |
| 负数（例如 -1） | `file_a` 应该排在 `file_b` 前面 |
| 0               | 两者在比较规则下相等            |
| 正数（例如 1）  | `file_a` 应该排在 `file_b` 后面 |

注意：不是只能返回 `-1`、`0`、`1`，返回任意负数、零、正数都可以。

**1. 为什么返回 -1？**

代码：

```c
if (file_a->st.st_mtime > file_b->st.st_mtime)
    return -1;
```

假设：

```c
file_a 修改时间：12:00
file_b 修改时间：10:00
```

因为：

```c
12:00 > 10:00
```

条件成立，于是：

```c
return -1;
```

意思是：

file_a 应该排在 file_b 前面。

因此，较新的文件排在较旧的文件前面。

**2. 为什么返回 1？**

代码：

```c
if (file_a->st.st_mtime < file_b->st.st_mtime)
    return 1;
```

假设：

```c
file_a 修改时间：10:00
file_b 修改时间：12:00
```

因为：

```c
10:00 < 12:00
```

条件成立，于是：

```c
return 1;
```

意思是：

file_a 应该排在 file_b 后面。

这样，较新的文件仍然会排在前面。

**3. 为什么返回 0？**

代码：

```c
return strcmp(file_a->name, file_b->name);
```

这里不是直接返回 `0`，而是调用 `strcmp()` 比较文件名。

如果两个文件修改时间相同，就需要一个额外的排序规则。

例如：

```c
a.txt 修改时间：12:00
b.txt 修改时间：12:00
```

它们的修改时间相同，无法通过时间判断谁先谁后。

于是我们再按照文件名字母顺序排列。

`strcmp()` 的规则是：

```c
strcmp("apple", "banana")
```

返回负数，因为 `apple` 排在 `banana` 前面。

```c
strcmp("banana", "apple")
```

返回正数，因为 `banana` 排在 `apple` 后面。

```c
strcmp("apple", "apple")
```

返回 `0`，因为两个字符串相同。

所以这里的代码实现了：

**先按照修改时间从新到旧排序；修改时间相同，再按照文件名从小到大排序。**

**4.为什么比较 st_mtime 就能知道修改时间？**

 `FileInfo` 结构体：

```c
typedef struct {
    char *name;
    char *path;
    struct stat st;
    int stat_valid;
} FileInfo;
```

这里：

```c
struct stat st;
```

保存文件属性。

其中：

```c
st.st_mtime
```

保存文件最后修改时间。

它的类型是 `time_t`，本质上是一个用于表示时间的数值类型。

在 Linux 中，它表示从 Unix 时间起点（1970 年 1 月 1 日 00:00:00 UTC）到文件最后修改时刻经过的秒数。

例如，假设：

| 文件  | st_mtime（示意值） |
| ----- | ------------------ |
| a.txt | 1000               |
| b.txt | 3000               |
| c.txt | 2000               |

那么：

```c
file_a->st.st_mtime > file_b->st.st_mtime
```

本质上就是比较两个时间数值的大小。

数值越大，表示时间越晚。

因此：

```c
3000 > 2000 > 1000
```

排序结果就是：

```c
b.txt
c.txt
a.txt
```

这就是按修改时间从新到旧排序的原理。

#### 2.对文件进行按照文件名字典序（字母顺序）排序

```c
int compare_names(const void *a, const void *b)
{
    const FileInfo *file_a = (const FileInfo *)a;
    const FileInfo *file_b = (const FileInfo *)b;

    return strcmp(file_a->name, file_b->name);
}
```

**1.** `int compare_names(const void *a, const void *b)`

这一行定义了一个函数。

**（1）**`int`

表示函数的返回值类型是 `int`，也就是这个函数执行完毕后，会返回一个整数。

为什么需要返回整数？

因为这个函数的任务是比较两个文件名的大小关系。

比较结果有三种：

| 返回值 | 含义                       |
| ------ | -------------------------- |
| 小于 0 | 第一个文件名排在第二个前面 |
| 等于 0 | 两个文件名相同             |
| 大于 0 | 第一个文件名排在第二个后面 |

**（2）**`compare_names`

这是函数的名字。

`compare` 表示比较。

`names` 表示名字。

合起来就是：比较文件名。

**（3）**`const void *a, const void *b`

这是函数的两个参数。

- `a`：指向第一个待比较的数据。
- `b`：指向第二个待比较的数据。

首先，`void *` 是什么？

`void *` 是一种通用指针，可以指向不同类型的数据。

其次，为什么前面有 `const`？

```
const void *a
```

表示不能通过指针 `a` 修改它所指向的数据。

因为这个函数只负责比较文件名，不应该修改文件信息。

**2.** `const FileInfo *file_a = (const FileInfo *)a;`

这一行是整段代码中比较重要的一行。

**(1)**`FileInfo`

例如，代码中可能有这样的定义：

```c
typedef struct
{
    char name[256];
    struct stat info;
} FileInfo;
```

其中：

- `name`：保存文件名。
- `info`：保存文件属性。

**（2）**`(const FileInfo *)a`

这是强制类型转换。

前面：

```c
const void *a
```

只是一个通用指针。

但是现在知道，传进来的数据实际上是一个 `FileInfo` 类型的结构体。

所以需要把它转换成：

```c
const FileInfo *
```

也就是指向 `FileInfo` 结构体的指针。

**（3）**`const FileInfo *file_a`

声明一个指针变量 `file_a`。

它指向一个 `FileInfo` 类型的结构体。

由于有 `const`，不能通过 `file_a` 修改结构体内容。

因此，这一行的整体作用是：

把通用指针 `a` 转换为指向 FileInfo 结构体的指针，并用 file_a 保存。

#### 3.颜色

 GNU/Linux `ls` 比较直观的一个功能：**根据文件类型显示不同颜色**。

| 文件类型      | 颜色     |
| ------------- | -------- |
| 目录          | 蓝色     |
| 普通文件      | 默认颜色 |
| 可执行文件    | 绿色     |
| 符号链接      | 青色     |
| FIFO 管道     | 黄色     |
| Socket 套接字 | 紫色     |

#### 4.ANSI 转义序列（ANSI Escape Sequence）

终端颜色并不是由 `printf()` 的特殊参数直接设置的，而是通过一种特殊字符串控制的，叫作 **ANSI 转义序列**。

例如：

```c
printf("\033[31m红色文字\033[0m\n");
```

输出红色文字。

其中：

- `\033`：转义字符 ESC。
- `[31m`：设置文字为红色。
- `\033[0m`：恢复终端默认颜色。

常用颜色代码：

| 代码 | 颜色         |
| ---- | ------------ |
| `30` | 黑色         |
| `31` | 红色         |
| `32` | 绿色         |
| `33` | 黄色         |
| `34` | 蓝色         |
| `35` | 紫色         |
| `36` | 青色         |
| `37` | 白色         |
| `0`  | 恢复默认颜色 |

#### 5. `get_file_color()`

```c
const char *get_file_color(const FileInfo *file)
{
    if (!file->stat_valid)
        return "\033[0m";
    mode_t mode = file->st.st_mode;
    // 目录：蓝色
    if (S_ISDIR(mode))
        return "\033[34m";
    // 符号链接：青色
    if (S_ISLNK(mode))
        return "\033[36m";
    // FIFO 管道：黄色
    if (S_ISFIFO(mode))
        return "\033[33m";

    // Socket：紫色
    if (S_ISSOCK(mode))
        return "\033[35m";
    // 可执行文件：绿色
    if (mode & (S_IXUSR | S_IXGRP | S_IXOTH))
        return "\033[32m";
    // 普通文件：默认颜色
    return "\033[0m";
}
```

**1. 函数声明**

```c
const char *get_file_color(const FileInfo *file)
```

拆开看：

| 部分                   | 含义                             |
| ---------------------- | -------------------------------- |
| `const char *`         | 返回一个字符串常量的地址         |
| `get_file_color`       | 函数名称                         |
| `const FileInfo *file` | 接收一个指向文件信息结构体的指针 |

**2. 获取文件模式**

```c
mode_t mode = file->st.st_mode;
```

`st_mode` 保存文件类型和权限信息。

**3. 判断目录**

```c
if (S_ISDIR(mode))
    return "\033[34m";
```

如果文件是目录，就返回蓝色控制字符串。

**4. 判断可执行文件**

```c
if (mode & (S_IXUSR | S_IXGRP | S_IXOTH))
    return "\033[32m";
```

这里使用了按位与运算符 `&`。

三个宏分别表示：

| 宏        | 含义                   |
| --------- | ---------------------- |
| `S_IXUSR` | 文件所有者具有执行权限 |
| `S_IXGRP` | 文件所属组具有执行权限 |
| `S_IXOTH` | 其他用户具有执行权限   |

只要其中任意一个执行权限存在，表达式就不为零，程序就返回绿色。

注意：目录的执行权限表示可以进入目录，所以先判断目录，避免把目录误判为普通可执行文件。

#### 6.isatty()

```c
isatty(STDOUT_FILENO)
```

`isatty()` 用来判断一个文件描述符是否连接到终端。

其中：

- `STDOUT_FILENO`：标准输出，对应文件描述符 `1`。
- 返回非零：标准输出连接到终端。
- 返回 `0`：标准输出不是终端，例如被重定向或通过管道传递。

头文件:

```c
#include <unistd.h>
```