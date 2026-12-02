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