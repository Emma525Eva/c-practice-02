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
