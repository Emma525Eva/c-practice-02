# ls note 07

#### 1.选项

| 选项 | 功能             | 涉及知识         |
| ---- | ---------------- | ---------------- |
| -a   | 显示隐藏文件     | 字符串判断       |
| -l   | 显示文件详细信息 | stat、权限、时间 |
| -R   | 递归显示子目录   | 递归函数         |
| -t   | 按修改时间排序   | qsort、比较函数  |
| -r   | 反向排序         | 数组交换         |
| -i   | 显示inode        | 文件系统         |
| -s   | 显示文件占用块数 | struct stat      |

#### 2.命令行参数解析——argc、argv和getopt

**1.argc和argv**

main函数

```c
int main(int argc,char *argv[])
```

这两个参数由操作系统启动程序时传递。

- argc：命令行参数的数量
- argv：保存命令行参数的字符串数组

例如执行

```
./ls3 -al test_dir
```

可以理解为

| 数组位置 | 内容     |
| -------- | -------- |
| argv[0]  | ./ls3    |
| argv[1]  | -al      |
| argv[2]  | test_dir |

因此

```
argv==3
```

**2.getopt（）的作用**

```c
while ((opt = getopt(argc, argv, "alRtris")) != -1)
{
    switch (opt)
    {
        case 'a':
            options->show_all = 1;
            break;
        case 'l':
            options->long_format = 1;
            break;
    }
}
```

getopt会逐个解析命令行选项。

**3.使用结构体保存选项**

```c
typedef struct
{
    int show_all;
    int long_format;
    int recursive;
    int sort_time;
    int reverse;
    int show_inode;
    int show_blocks;
} Options;
```

好处：不用给每个函数传递七个不同的选项参数，只需要传递一个结构体指针

```c
const Options *options
```

例如：

```c
if (options->show_all)
```

表示检查是否启用了 `-a`。

#### 3.Linux文件操作——opendir、readdir和closedir

Linux把目录也看作一种文件系统对象。

**1.打开目录**

```c
DIR *dir=opendir(path);
```

- `DIR`：目录流类型
- `dir`：指向目录流的指针
- `opendir()`：打开指定目录

例如

```c
DIR *dir=opendir(".");
```

表示打开当前目录。

> 函数原型
>
> ```c
> DIR *opendir(const char *name);
> ```
>
> 参数是目录路径（字符串），可以是相对路径、绝对路径：
>
> - `"."`：当前目录

如果打开失败：

```c
if(dir==NULL)
{
perror(path);
return;
}
```

**2.读取目录内容**

```c
struct dirent *entry;
while((entry=readdir(dir))!=NULL)
{
printf("%s\n",entry->d_name);
}
```

- `struct dirent`：保存目录条目信息的结构体。
- `readdir()`：每次读取一个目录条目。
- `entry->d_name`：当前条目的名称。

**3.关闭目录**

```c
closedir(dir);
```

为什么必须关闭：

因为`opendir()`会占用系统资源。打开之后不关闭，程序运行过程中可能积累未释放的目录资源。

#### 4.文件属性——struct stat和lstat()

如果只使用`readdir()`，只能获得文件名。但`ls -l`需要显示：

- 文件类型
- 文件权限
- 硬链接数量
- 用户名
- 组名
- 文件大小
- 修改时间

这些信息需要通过文件属性获取。

**1.`struct stat`**

```c
struct stat file_info;
```

它是Linux提供的文件属性结构体。

例如：

```c
lstat(path,&file_info);
```

执行成功后，`file_info`中就保存了文件属性。

常用成员：

| 成员      | 含义           |
| --------- | -------------- |
| st_mode   | 文件类型和权限 |
| st_ino    | inode编号      |
| st_nlink  | 硬链接数量     |
| st_uid    | 用户ID         |
| st_gid    | 组ID           |
| st_size   | 文件大小       |
| st_mtime  | 最后修改时间   |
| st_blocks | 占用的磁盘块数 |

**2.`lstat()`和`stat()`区别**

假设：

```c
ln -s ls3.c test_link
```

创建了一个指向`ls3.c`的符号链接。

- stat（）：获取符号链接指向的目标文件属性。
- lstat（）：获取符号链接自身的属性。

实现ls时，使用lstat（），这样就可以识别符号链接本身。

例如输出：

```c
lrwxrwxrwx ... test_link
```

开头的l就表示符号链接。

#### 5.动态内存管理——`malloc()`、`realloc()`和`free()`

**1.定义文件信息结构体**

```c
typedef struct
{
char *name;
char *path;
struct stat st;
int stat_valid;
}FileInfo;
```

每个文件对应一个`FileInfo`。

其中：

- name：文件名；
- path：完整路径；
- st：文件属性；
- stat_valid：文件属性是否获取成功。

**2.为什么需要realloc（）**

动态数组最重要的三个变量：

```c
FileInfo *files=NULL;
size_t count=0;
size_t capacity=0;
```

| 变量     | 含义               |
| -------- | ------------------ |
| files    | 动态数组的起始地址 |
| count    | 当前实际元素数量   |
| capacity | 当前分配的容量     |

当空间不足时：

```c
FileInfo *new_files=realloc(files,new_capacity*sizeof(FileInfo));
```

realloc（）可以调整已经分配的内存大小。

采用容量翻倍策略：

```
初始容量：0
第一次分配：16
第二次扩容：32
第三次扩容：64
第四次扩容：128
```

这样可以减少频繁分配内存的次数。

**3.为什么需要free**

分配了内存，就必须在不再使用时释放。

例如：

```c
free(files[i].name);
free(files[i].path);
free(files);
```

这里有一个特别容易出错的地方：

`files` 是动态数组，而每个元素内部的 `name` 和 `path` 也分别使用了动态内存。

所以不能只释放最外层的 `files`，还要释放每个元素内部申请的内存。

#### 6.排序——`qsort()`和比较函数

实现两种排序方式:

- 默认按文件名排序
- `-t`按修改时间排序

**1.文件名排序**

```c
int compare_names(const void *a, const void *b)
{
    const FileInfo *file_a = (const FileInfo *)a;
    const FileInfo *file_b = (const FileInfo *)b;
    return strcmp(file_a->name, file_b->name);
}
```

```c
qsort(files, count, sizeof(FileInfo), compare_names);
```

四个参数分别表示：

| 参数               | 含义           |
| ------------------ | -------------- |
| `files`            | 要排序的数组   |
| `count`            | 元素数量       |
| `sizeof(FileInfo)` | 每个元素的大小 |
| `compare_names`    | 比较函数       |

比较函数的返回值决定顺序：

| 返回值 | 含义             |
| ------ | ---------------- |
| 小于 0 | 第一个元素排前面 |
| 等于 0 | 两个元素相等     |
| 大于 0 | 第二个元素排前面 |

**2.按时间排序**

```c
if (file_a->st.st_mtime > file_b->st.st_mtime)
    return -1;
if (file_a->st.st_mtime < file_b->st.st_mtime)
    return 1;
return strcmp(file_a->name, file_b->name);
```

`st_mtime` 越大，说明修改时间越新。

因此：

- 时间大的排前面。
- 时间小的排后面。
- 时间相同时，再按文件名排序。

**3.`-r`如何实现**

没有重新写一个排序函数，而是把排序后的数组反过来：

```c
for (size_t i = 0; i < count / 2; i++)
{
    FileInfo temp = files[i];
    files[i] = files[count - 1 - i];
    files[count - 1 - i] = temp;
}
```

例如：

```c
原数组：
A B C D E
反转后：
E D C B A
```

#### 7.递归——实现`-R`

普通 `ls` 只显示当前目录：

```c
test_dir/
    a.txt
    b.txt
    subdir/
```

而 `ls -R` 需要继续进入 `subdir`，显示它内部的内容。

**1. 递归是什么？**

递归就是一个函数在执行过程中调用自己。

逻辑可以简化为：

```c
void list_directory(const char *path, const Options *options)
{
    // 打开当前目录
    // 读取当前目录内容
    // 显示当前目录内容
    // 遍历当前目录中的条目
    // 如果遇到子目录，就再次调用自己
}
```

核心代码：

```c
if (S_ISDIR(files[i].st.st_mode))
{
    list_directory(files[i].path, options);
}
```

意思是：

如果当前文件是目录，就再次调用 `list_directory()`，读取这个子目录。

**2. 为什么必须跳过** `.` **和** `..`**？**

Linux 每个目录中都有两个特殊目录项：

- `.`：当前目录。
- `..`：上一级目录。

如果不跳过：

```
test_dir
    .
        test_dir
            .
                test_dir
                    ...
```

程序就会不断重复进入目录，造成无限递归。

因此：

```c
if (strcmp(files[i].name, ".") == 0 ||strcmp(files[i].name, "..") == 0)
{
    continue;
}
```

**3. 为什么使用** `lstat()` **能避免符号链接递归？**

假设目录中有一个符号链接：

```
test_dir/
    subdir/
    link_dir -> subdir
```

如果程序跟随符号链接，就可能反复进入同一个目录，甚至遇到链接循环。

使用 `lstat()` 可以识别链接本身，而不是把它当成目标目录。

因此递归时：

```c
if (S_ISDIR(files[i].st.st_mode))
```

符号链接不会被当作普通目录递归进入。

#### 8.文件权限、颜色和格式化输出

**1. 文件权限**

例如：

```
-rwxr-xr--
```

总共 10 个字符：

```
- rwx r-x r--
```

分别表示：

- 第 1 位：文件类型。
- 第 2～4 位：文件所有者权限。
- 第 5～7 位：所属组权限。
- 第 8～10 位：其他用户权限。

通过位运算判断权限：

```c
permissions[1] = (mode & S_IRUSR) ? 'r' : '-';
```

- `mode`：文件权限信息。
- `S_IRUSR`：所有者读权限对应的掩码。
- `&`：按位与运算。
- 如果结果不为 0，就说明有读权限。

**2. 获取用户名和组名**

```c
struct passwd *user=detpwuid(file->st.st_uid);
struct group *group=getgrgid(file->st.st_gid);
```

文件属性中保存的是数字用户ID和组ID。

这两个函数可以把数字ID转换成对应的用户名和组名。

**3.修改时间格式化**

```c
localtime_r(&file->st.st_mtime,&time_info);
```

将时间转换为本地时间。

然后

```c
strftime(time_string,sizeof(time_string),"%b %d %H:%M",&time_info);
```

将时间转换成类似：

```
Nov 30 21:07
```

**4. 文件颜色**

例如：

```c
if(S_ISDIR(mode))
return "\033[34m";
```

这里的 `\033[34m` 是 ANSI 终端颜色控制序列，表示蓝色。

常见颜色：

| 控制序列   | 颜色         |
| ---------- | ------------ |
| `\033[31m` | 红色         |
| `\033[32m` | 绿色         |
| `\033[33m` | 黄色         |
| `\033[34m` | 蓝色         |
| `\033[35m` | 紫色         |
| `\033[36m` | 青色         |
| `\033[0m`  | 恢复默认颜色 |

还使用：

```
isatty(STDOUT_FILENO)
```

判断输出是否连接到终端。

如果输出被重定向到文件，就不输出颜色控制序列，避免文件中出现乱码控制字符。

#### 9.程序运行与编译

**1. 编译 C 文件**

```
gcc -Wall -Wextra -std=c11 ls3.c -o ls3
```

各部分的含义：

| 内容       | 含义                   |
| ---------- | ---------------------- |
| `gcc`      | C 语言编译器           |
| `-Wall`    | 开启常见警告           |
| `-Wextra`  | 开启额外警告           |
| `-std=c11` | 使用 C11 标准          |
| `ls3.c`    | 源代码文件             |
| `-o ls3`   | 指定生成的可执行文件名 |

编译成功后，就会生成 `ls3`。

**2. 为什么执行** `./ls3`**？**

- `.`：当前目录。
- `/`：路径分隔符。
- `ls3`：可执行程序。

所以：

```
./ls3
```

就是运行当前目录下的 `ls3`。

如果直接执行：

```
ls3
```

Shell 通常只会在 `PATH` 指定的目录中寻找程序，而不会自动寻找当前目录。
