# ls note 05

#### 1.mode_t mode

```c
struct stat file_info;
lstat(path, &file_info);
```

`lstat()` 会把文件属性保存到 `file_info` 中。

其中：

```c
file_info.st_mode
```

保存了文件的类型和权限信息。

`mode_t` 就是用来表示这种文件模式信息的类型。

所以：

```c
const char *get_file_type(mode_t mode)
```

意思是：**传入文件模式，返回一个表示文件类型的字符串。**

#### 2.S_ISDIR(mode)

```c
if (S_ISDIR(mode))
    return "目录";
```

它是在判断当前文件是不是目录。

常见判断宏：

| 宏           | 判断结果 |
| ------------ | -------- |
| `S_ISDIR()`  | 目录     |
| `S_ISREG()`  | 普通文件 |
| `S_ISLNK()`  | 符号链接 |
| `S_ISCHR()`  | 字符设备 |
| `S_ISBLK()`  | 块设备   |
| `S_ISFIFO()` | 管道     |
| `S_ISSOCK()` | 套接字   |

这些宏都可以使用 `sys/stat.h` 中的声明。

#### 3.输出文件类型

```c
void print_file_info(const FileInfo *file,const Options *options)
{
    if(!file->stat_valid)
    {
        printf("%s 属性获取失败\n",file->name);
        return;
    }
    if(options->show_inode)
    {
        printf("%-12llu",(unsigned long long)file->st.st_ino;
    }
    if(options->show_blocks)
    {
        printf("%-8llu",(unsigned long long)file->st.st_blocks);
    }
    if(options->long_format)
    {
        printf("%-12s",get_file_type(file->st.st_mode));
        printf("%-12lld",(long long)file->st.st_size);
    }
    printf("%s\n",file->name);
}
```

1. `void`

表示这个函数没有返回值。

也就是说，它只负责打印文件信息，不需要把计算结果返回给调用者。

2.`const FileInfo *file`

表示传入一个指向 `FileInfo` 的指针，但这个函数只读取文件信息，不修改它。

例如：

```c
file->name
file->st.st_size
file->st.st_ino
```

这些都是读取操作。

3.错误处理

```c
file->stat_valid
```

`file` 是结构体指针。访问结构体指针成员时，可以使用：

```c
file->成员名称
```

之前 `add_file_info()` 中的代码吗？

```c
if (lstat(file->path, &file->st) == 0)
    file->stat_valid = 1;
else
{
    file->stat_valid = 0;
    perror(file->path);
}
```

这里：

- `lstat()` 成功，`stat_valid = 1`。
- `lstat()` 失败，`stat_valid = 0`。

因此，`stat_valid` 用来记录文件属性是否成功获取。

4.

```c
return;
```

表示立即结束当前函数。

5.`options->show_inode`

这是读取选项结构体中的 `show_inode` 成员。

例如：

```
./ls2 -i
```

解析参数时：

```c
case 'i':
    options->show_inode = 1;
    break;
```

因此：

```c
if (options->show_inode)
```

条件成立，就执行大括号中的代码。

如果没有输入 `-i`，`show_inode` 默认是 0，代码就会跳过。

6.

```c
file->st.st_ino
```

访问 `struct stat` 中的 `st_ino` 成员。

它保存文件的 inode 编号。

7.`%-12llu`

```c
printf("%-12llu", ...);
```

格式说明符拆开：

| 部分  | 含义                         |
| ----- | ---------------------------- |
| `%`   | 格式说明符开始               |
| `-`   | 左对齐                       |
| `12`  | 最小字段宽度为 12            |
| `llu` | 输出 unsigned long long 整数 |

#### 4.权限字符串的含义

```c
-rwxr-xr--
```

**文件类型**

```
-
```

普通文件

**所有者权限**

```
rwx
```

读、写、执行

**所属组权限**

```
r-x
```

读、执行

**其他用户权限**

```
r--
```

只读

#### 5.Linux 使用 `struct stat` 中的 `st_mode` 保存文件类型和权限信息

例如：

```c
file->st.st_mode
```

其中：

- `S_IRUSR`：所有者读权限。
- `S_IWUSR`：所有者写权限。
- `S_IXUSR`：所有者执行权限。
- `S_IRGRP`：所属组读权限。
- `S_IWGRP`：所属组写权限。
- `S_IXGRP`：所属组执行权限。
- `S_IROTH`：其他用户读权限。
- `S_IWOTH`：其他用户写权限。
- `S_IXOTH`：其他用户执行权限。

#### 6.get_permissions

```c
void get_permissions(mode_t mode, char permissions[11])
```

拆开来看：

- `void`：函数不需要返回值。
- `get_permissions`：函数名称。
- `mode_t mode`：接收文件的类型和权限信息。
- `char permissions[11]`：接收一个字符数组，用来保存生成的权限字符串。

为什么数组是 11 个位置？

因为权限字符串有 10 个字符，还需要一个字符串结束标志 `\0`。

#### 7.

| 头文件    | 用途                |
| --------- | ------------------- |
| `<pwd.h>` | 根据 UID 查询用户名 |
| `<grp.h>` | 根据 GID 查询组名   |

1.**查询用户名：**

```c
struct passwd *user = getpwuid(file->st.st_uid);
```

`getpwuid()` 根据用户 ID 查找用户信息。

例如，假设：

```c
file->st.st_uid
```

得到用户 ID `1000`，系统可能查到用户名 `emma`。

用户名保存在：

```c
user->pw_name
```

2.**查询所属组名称：**

```c
struct group *group = getgrgid(file->st.st_gid);
```

`getgrgid()` 根据组 ID 查找组信息。

组名保存在：

```c
group->gr_name
```

3.终端命令

- `id`：查看当前用户的 UID 和所属组 GID。
- `ls -ln`：以数字形式显示所有者和所属组，而不是用户名和组名

`id` **的输出**

```
uid=1000(emma) gid=1000(emma) groups=1000(emma),4(adm),24(cdrom)...
```

重点看前两个字段：

```
uid=1000(emma)
gid=1000(emma)
```

- `uid=1000`：当前用户的用户 ID 是 1000。
- `(emma)`：用户名称是 emma。
- `gid=1000`：当前用户的主要组 ID 是 1000。
- `(emma)`：主要组名称是 emma。

`ls -ln` **的输出**

```
-rwxrwxr-x 1 1000 1000 21312 Nov 29 21:52 ls2
```

拆开来看：

| 内容           | 含义           |
| -------------- | -------------- |
| `-rwxrwxr-x`   | 文件类型和权限 |
| `1`            | 硬链接数量     |
| `1000`         | 文件所有者 UID |
| `1000`         | 文件所属组 GID |
| `21312`        | 文件大小       |
| `Nov 29 21:52` | 最后修改时间   |
| `ls2`          | 文件名         |

注意：`ls -ln` 使用数字显示 UID 和 GID，而普通 `ls -l` 会尝试将它们转换成用户名和组名。

#### 8.

1.

```c
struct passwd *user = getpwuid(file->st.st_uid);
```

**第一部分：**

```c
file->st.st_uid
```

获取文件所有者的 UID。

例如，你的 `ls2` 文件：

```c
st_uid = 1000
```

**第二部分：**

```c
getpwuid(1000)
```

根据 UID 查询系统用户信息。

**第三部分：**

```c
user->pw_name
```

获取用户名，例如：

```c
emma
```

如果找不到对应用户，`getpwuid()` 会返回 `NULL`，所以要判断指针是否为空。

2.

```c
struct group *group = getgrgid(file->st.st_gid);
```

根据文件的 GID 查询用户组信息。

获取组名：

```c
group->gr_name
```

你的文件 GID 是 `1000`，所以查询结果应该是 `emma`。

#### 9.

1.`st_nlink` 表示文件的硬链接数量。

2.

```c
struct tm time_info;
localtime_r(&file->st.st_mtime, &time_info);
```

它把文件保存的时间转换成方便读取的年月日、时分秒等信息。

3.

```c
char time_string[32];
strftime(time_string,sizeof(time_string),"%b %d %H:%M",&time_info);
```

它把时间转换成字符串。

例如：

```c
Nov 29 21:52
```

这里的格式：

| 格式 | 含义          | 示例 |
| ---- | ------------- | ---- |
| `%b` | 英文月份缩写  | Nov  |
| `%d` | 日期          | 29   |
| `%H` | 24 小时制小时 | 21   |
| `%M` | 分钟          | 52   |

4.`localtime_r()`

```c
localtime_r(&file->st.st_mtime, &time_info);
```

参数一：文件修改时间的地址。

参数二：存放转换结果的 `struct tm` 结构体地址。

返回值：成功返回 `&time_info`，失败返回 `NULL`。

5.`strftime()`

```c
strftime(time_string, sizeof(time_string),"%b %d %H:%M", &time_info);
```

四个参数分别是：

1. `time_string`：存放格式化时间的数组。
2. `sizeof(time_string)`：数组容量，防止写出数组范围。
3. `"%b %d %H:%M"`：时间显示格式。
4. `&time_info`：需要格式化的时间信息。

#### 10.qsort()

C 标准库提供了 `qsort()`，可以对数组排序。

它的函数原型：

```c
void qsort(
    void *base,
    size_t nmemb,
    size_t size,
    int (*compar)(const void *, const void *)
);
```

四个参数分别是：

| 参数     | 含义               |
| -------- | ------------------ |
| `base`   | 要排序的数组首地址 |
| `nmemb`  | 数组元素数量       |
| `size`   | 每个元素的字节大小 |
| `compar` | 比较函数           |