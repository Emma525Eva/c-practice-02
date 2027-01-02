# note 1

### 1.实现提示符函数

```c
void print_prompt(void){
    char cwd[PATH_MAX];
    if(getcwd(cwd,sizeof(cwd))==NULL){
        perror("getcwd");
        return;
    }
    printf("\033[1;32mshell\033[0m:");
    printf("\033[1;34m%s\033[0m ",cwd);
    printf("$ ");
    fflush(stdout);
}
```

这个函数负责显示 Shell 提示符。

讲解：

```c
char cwd[PATH_MAX];
```

- `PATH_MAX`就是当前系统里，一个完整路径名允许的最大字节数（一般包含末尾`\0`）。
- 在Linux中通常定义在`<limits.h>`中，一般是4096；
- 不需要自己写`#define path_max`，系统头文件里已经包含。

```c
if(getcwd(cwd,sizeof(cwd))==NULL)
```

- `getcwd()` 用于获取当前工作目录。

  它的函数原型是：

  ```c
  char *getcwd(char *buf, size_t size);
  ```

  参数：

  - `buf`：用于保存当前目录的字符数组。
  - `size`：字符数组的容量。

  返回值：

  - 成功：返回 `buf`。
  - 失败：返回 `NULL`。

- `getcwd(cwd,sizeof(cwd)`：获取当前工作目录的绝对路径，写进`cwd`。

```c
printf("\033[1;32mshell\033[0m:");
printf("\033[1;34m%s\033[0m ",cwd);
```

这里使用 ANSI 转义序列给终端文字添加颜色：

- `\033[1;32m`：绿色加粗。
- `\033[1;34m`：蓝色加粗。
- `\033[0m`：恢复默认颜色。

```c
fflush(stdout);
```

- 强制刷新标准输出，确保提示符立即显示，而不是留在输出缓冲区里。

### 2.实现Shell主循环

```c
void shell_loop(void){
    char input[INPUT_SIZE];
    while(1){
        //显示命令提示符
        print_prompt();
        //获取用户输入
        if(fgets(input,sizeof(input),stdin)==NULL){
            printf("\n");
            break;
        }
        //去掉输入末尾的换行符
        input[strcspn(input,"\n")]='\0';
        //忽略空输入
        if(strlen(input)==0){
            continue;
        }
        //输入exit时退出shell
        if(strcmp(input,"exit")==0){
            break;
        }
    }
}
```

Shell 的工作方式就是：

1. 显示提示符。
2. 等待用户输入。
3. 处理用户输入。
4. 再次显示提示符。

只要没有退出，就一直重复。

解释：

**获取用户输入**

```c
fgets(input, sizeof(input), stdin);
```

函数原型：

```c
char *fgets(char *str, int n, FILE *stream);
```

参数：

- `str`：保存输入内容的数组。
- `n`：最多读取的字符数（包含终止空字符所需空间）。
- `stream`：输入来源，这里是 `stdin`，也就是键盘输入。

例如，用户输入：

```
ls -l
```

那么 `input` 中通常保存：

```
ls -l\n\0
```

注意：`fgets()` 会保留换行符，所以需要处理。

**删除换行符**

```c
input[strcspn(input, "\n")] = '\0';
```

假设：

```c
input = "hello\n";
```

那么：

```c
strcspn(input, "\n")
```

会返回第一个换行符的位置。然后将该位置替换成：

```c
'\0'
```

最终字符串变成：

```
hello\0
```

**判断空行**

```c
if (strlen(input) == 0) {
    continue;
}
```

如果用户直接按回车，删除换行符后，字符串长度就是 0。

`continue` 的作用是跳过本次循环剩余部分，直接进入下一轮循环。

**判断退出命令**

```c
if (strcmp(input, "exit") == 0)
```

`strcmp()` 用来比较两个字符串。

返回值：

- `0`：两个字符串相同。
- 小于 `0`：第一个字符串小于第二个字符串。
- 大于 `0`：第一个字符串大于第二个字符串。

如果用户输入 `exit`，就执行：

```c
break;
```

跳出 `while` 循环，Shell 结束。