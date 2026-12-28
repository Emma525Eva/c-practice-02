# shell note 11

### 一、 Shell 内置命令

Shell 执行命令有两种不同的方式。

**第一种：外部命令**

例如：

```bash
ls
cat
grep
mkdir
```

这些命令通常对应系统中的可执行文件。

可以使用：

```c
fork();
execvp();
waitpid();
```

来执行它们。

**第二种：内置命令**

例如：

```b
cd
exit
pwd
```

这些命令由 Shell 自己实现，不需要通过 `execvp()` 启动外部程序。

为什么需要内置命令？

来看 `cd`。

#### 1. 为什么 cd 必须在父进程中执行？

假设当前目录是：

```b
/home/user
```

输入：

```
cd /home
```

如果按照普通命令的执行方式：

```c
pid_t pid = fork();

if (pid == 0)
{
    chdir("/home");
    _exit(0);
}
else
{
    waitpid(pid, NULL, 0);
}
```

执行过程：

**Shell 父进程**

当前目录：`/home/user`



fork()



**父进程**

```
/home/user
```

**子进程**

chdir("/home")

```
/home
```



子进程退出



**Shell 父进程**

当前目录仍然是：`/home/user`

为什么？

因为 `fork()` 创建的子进程拥有独立的进程运行环境。

子进程调用：

```c
chdir("/home");
```

只会改变子进程自己的当前工作目录。

不会改变父进程的工作目录。

所以：**cd 必须在 Shell 父进程中直接执行，不能放在 fork() 创建的子进程中。**

### 二、学习三个重要函数

#### 1. chdir()：切换当前工作目录

函数原型：

```c
#include <unistd.h>

int chdir(const char *path);
```

作用：**改变当前进程的工作目录。**

例如：

```c
chdir("/home");
```

相当于：

```b
cd /home
```

返回值：

| 返回值 | 含义     |
| ------ | -------- |
| 0      | 切换成功 |
| -1     | 切换失败 |

例如：

```c\
if (chdir("/home") == -1)
{
    perror("chdir");
}
```

这里如果目录不存在，就会输出错误信息。

**绝对路径和相对路径**

绝对路径：

```b
cd /home/user
```

以 `/` 开头。

相对路径：

```b
cd test
```

相对于当前工作目录。

例如当前目录是：

```
/home/user
```

执行：

```
cd test
```

就会进入：

```
/home/user/test
```

`chdir()` 本身就支持这两种路径，不需要手动判断。

#### 2. getcwd()：获取当前工作目录

函数原型：

```c
#include <unistd.h>

char *getcwd(char *buf, size_t size);
```

作用：**获取当前进程的绝对工作目录。**

例如：

```c
char cwd[1024];

if (getcwd(cwd, sizeof(cwd)) != NULL)
{
    printf("%s\n", cwd);
}
else
{
    perror("getcwd");
}
```

假设当前目录是：

```
/home/user/C_Projects
```

那么：

```
cwd
```

保存的就是：

```
/home/user/C_Projects
```

注意：

**`getcwd()` 成功返回传入的 `buf`，失败返回 `NULL`。**

这里暂时使用固定长度数组，后续再学习如何动态分配路径空间。

#### 3. getenv()：获取环境变量

函数原型：

```c
#include <stdlib.h>

char *getenv(const char *name);
```

作用：**获取指定环境变量的值。**

例如：

```c
char *home = getenv("HOME");
```

在 Linux 中：

```b
echo $HOME
```

通常会输出：

```
/home/user
```

所以：

```c
getenv("HOME");
```

就可以获得用户的家目录。

为什么需要它？

因为用户输入：

```b
cd
```

没有提供路径时，Shell 通常应该切换到用户的家目录。

因此可以这样处理：

```c
char *home = getenv("HOME");

if (home == NULL)
{
    fprintf(stderr, "HOME not set\n");
}
else
{
    chdir(home);
}
```

### 三、实现 cd 命令

核心代码：

```c
int change_directory(char **argv, char **previous_dir)
{
    char *target = NULL;

    if (argv[1] == NULL)
    {
        target = getenv("HOME");

        if (target == NULL)
        {
            fprintf(stderr, "cd: HOME not set\n");
            return -1;
        }
    }
    else if (strcmp(argv[1], "-") == 0)
    {
        if (*previous_dir == NULL)
        {
            fprintf(stderr, "cd: OLDPWD not set\n");
            return -1;
        }

        target = *previous_dir;
    }
    else
    {
        target = argv[1];
    }

    if (argv[2] != NULL)
    {
        fprintf(stderr, "cd: too many arguments\n");
        return -1;
    }

    char *old_dir = get_current_dir();

    if (old_dir == NULL)
    {
        perror("getcwd");
        return -1;
    }

    if (chdir(target) == -1)
    {
        perror("cd");
        free(old_dir);
        return -1;
    }

    free(*previous_dir);
    *previous_dir = old_dir;

    if (argv[1] != NULL && strcmp(argv[1], "-") == 0)
    {
        char *new_dir = get_current_dir();

        if (new_dir == NULL)
        {
            perror("getcwd");
            return -1;
        }

        printf("%s\n", new_dir);
        free(new_dir);
    }

    return 0;
}
```

**第一：没有参数时**

```c
if (argv[1] == NULL)
```

例如：

```
cd
```

此时：

```
argv[0] = "cd";
argv[1] = NULL;
```

所以使用：

```c
getenv("HOME");
```

获得用户家目录。

**第二：处理 cd -**

```c
else if (strcmp(argv[1], "-") == 0)
```

这里：

```c
target = *previous_dir;
```

将目标目录设置为上一次工作目录。

**第三：保存原来的目录**

```c
char *old_dir = get_current_dir();
```

在切换之前保存当前目录。

随后：

```c
chdir(target);
```

如果切换成功：

```c
free(*previous_dir);
*previous_dir = old_dir;
```

释放之前保存的旧历史目录，再把刚才的当前目录保存为新的历史目录。

如果 `chdir()` 失败，则不会更新历史目录。

这点非常重要，否则 `cd -` 可能切换到错误的位置。