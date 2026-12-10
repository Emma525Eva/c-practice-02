# shell note 01

#### 函数

```c
strlen()
strcmp()
strcpy()
strncpy()
strtok()
strdup()
malloc()
realloc()
free()
snprintf()
```

##### **1.字符串处理函数**

**1.`strlen()`——获取字符串长度**

1.作用：计算一个字符串中有多少个字符。

   注意：它不计算末尾的`\0`。

2.函数原型

```c
#include <string.h>
size_t strlen(const char *str);
```

参数：

- `const char *str`：需要计算长度的字符串
- `const`：表示函数不会通过这个指针修改字符串

返回值：返回字符串长度，类型为`size_t`。

3.示例

```c
#include <stdio.h>
#include <string.h>
int main(void)
{
char str[]="hello";
size_t len=strlen(str);
printf("字符串长度：%zu\n",len);
return 0;
}
```

输出：

```c
字符串长度：5
```

`strlen()` 从头开始数，遇到 `\0` 就停止。

**2.`strcmp()`——比较两个字符串**

1.作用：比较两个字符串是否相同，以及它们的字典序大小。

2.函数原型

```c
#include <string.h>
int strcmp(const char *strr1,const char *str2);
```

参数：

- `str1`：第一个字符串
- `str2`：第二个字符串

返回值：

- 小于0：str1小于str2
- 等于0：两个字符串相同
- 大于0：str1大于str2

注意：不要求返回值一定是-1、0、1。

3.示例：

```c
#include <stdio.h>
#include <string.h>
int main(void)
{
    char a[] = "apple";
    char b[] = "banana";
    int result = strcmp(a, b);
    if (result == 0){
        printf("两个字符串相同\n");
    }
    else if (result < 0){
        printf("a 小于 b\n");
    }
    else{
        printf("a 大于 b\n");
    }
    return 0;
}
```

输出：

```c
a 小于 b
```

4.`strcmp()`如何比较

它会从字符串的第一个字符开始，逐个比较字符。

**重点：** 比较字符串不能使用：

```c
if (a == b)
```

因为这里比较的是两个指针的地址，而不是字符串内容。

应该使用：

```c
if (strcmp(a, b) == 0)
```
**3.`strcpy()`——字符串**

1.作用：将一个字符串复制到另一个字符数组中。

2.函数原型

```c
#include <string.h>
char *strcpy(char *destl,const char *src);
```

参数：

- `dest`：目标字符串，也就是复制到哪里。
- `src`：源字符串，也就是从哪里复制。

返回值：返回目标字符串的指针`dest`。

3.示例

```c
#include <stdio.h>
#include <string.h>
int main(void)
{
 char src[]="hello";
 char dest[20];
 strcpy(dest,src);
 printf("%s\n",dest);
 return 0;
}
```

输出

```c
hello
```

4.注意事项

`strcpy()`不会检查目标数组是否足够大。

例如：

```c
char dest[3];
strcpy(dest, "hello");
```

这是错误的，因为：

- `"hello"` 需要 6 个字节（包含 `\0`）。
- `dest` 只有 3 个字节。

会造成缓冲区溢出，产生未定义行为。

**4.`strncpy()`——限制长度的字符串复制**

1.作用：最多复制指定数量的字符串。

2.函数原型

```c
#include <stdio.h>
char *strncpy(char *dest,const char *src,size_t n);
```

参数：

- `dest`:目标数组
- `src`:源字符串
- `n`:最多复制多少个字符

返回值：返回目标数组指针`dest`

3.示例

```c
#include <stdio.h>
#include <string.h>
int main(void)
{
 char src[]="hello";
 char dest[10];
 strncpy(dest,src,3);
 dest[3]='\0';
 printf("%s",dest);
 return 0;
}
```

输出

```c
hel
```

注意：这里为什么要写`dest[3]='\0'`

`strncpy()`有一个特点：如果源字符串长度大于等于n，它不会自动添加字符串结束符`\0`。

4.`strcpy() `和 `strncpy() `的区别

`strcpy()`:复制整个字符串，不检查目标空间。

`strncpy()`:最多复制n个字符，同样不检查目标空间，不一定自动添加`\0`

注意：`strncpy()`并不是真正意义上的安全版`strcpy()`。

**5.`strtok()`——字符串分割**

1.作用：按照指定的分隔符，将一个字符串分割成多个部分。

2.函数原型

```c
#include <string.h>
char *strtok(char *str,const char *delim);
```

参数：

- `str`:需要分割的字符串。
- `delim`:分隔符，可以包含多个不同的分隔字符。

返回值：

- 返回当前找到的字符串片段的指针。
- 没有更多片段时返回NULL。

3.示例

```c
#include <stdio.h>
#include <string.h>
int main(void)
{
 char str[]="hello,world,linux";
 char *token=strtok(str,",");
 while(token!=NULL)
 {
  printf("%s\n",token);
  token=strtok(NULL,",");
 }
 return 0;
}
```

输出

```c
hello
world
linux
```

第一次调用：

```c
strtok(str, ",");
```

传入原始字符串，开始分割。

第二次调用：

```c
strtok(NULL, ",");
```

传入 `NULL`，表示从上一次停止的位置继续分割。

第三次也是一样。

注意：`strtok()` 会直接修改原始字符串，把分隔符替换成 `\0`。

**6.`strdup()`——复制字符串并分配内存**

1.作用：复制一个字符串，并自动为复制出来的字符串申请动态内存。

2.函数原型

```c
#include <string.h>
char *strdup(const char *str);
```

注意：`strdup()` 是 POSIX 函数，不属于 ISO C 标准。Linux 环境中可以使用。

参数：

- `str`：需要复制的字符串。

返回值：

- 成功：返回新分配内存的地址
- 失败：返回NULL

3.示例

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void)
{
 char *src="hello";
 char *dest=strdup(src);
 if(dest==NULL){
  perror("strdup");
  return 1;
 }
 printf("%s\n",dest);
 free(dest);
 return 0;
}
```

输出

```c
hello
```

4.`strdup()`和`strcpy()`的区别

`strcpy()`：

```c
char dest[20];
strcpy(dest, "hello");
```

目标空间需要你提前准备。

`strdup()`：

```c
char *dest = strdup("hello");
```

它自动申请内存，不需要提前定义数组大小。

但注意：

```c
free(dest);
```

必须释放 `strdup()` 分配的内存。

#### 2.动态内存管理函数

**7.`malloc()`——动态内存申请**

1.作用：在程序运行过程中，向系统申请一块指定大小的内存。

2.函数原型

```c
#include  <stdlib.h>
void *malloc(size_t size);
```

参数:

- `size`：需要申请多少字节。

返回值：

- 成功：返回内存首地址
- 失败：返回NULL

3.示例

```c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
 int *p=malloc(sizeof(int));
 if(p==NULL){
  perror("malloc");
  return 1;
 }
 *p=100;
 printf("%d\n",*p);
 free(p);
 return 0;
}
```

输出

```c
100
```

**重点：malloc() 申请的内存不会自动初始化。**

**8.`realloc()`——重新调整内存大小**

1.作用：调整之前申请的内存空间大小。

2.函数原型

```c
#include <stdlib.h>
void *realloc(void *ptr,size_t size);
```

参数：

- `ptr`：原来申请的内存地址。
- `size`：调整后的内存大小。

返回值：

- 成功：返回调整后的内存地址
- 失败：返回NULL，原来的内存仍然有效（当size非0时）

3.示例

```c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
 int *arr=malloc(5*sizeof(int));
 if(arr==NULL){
  return 1;
 }
 for(int i=0;i<5;i++)
 {
  arr[i]=i+1;
 }
 int *tmp=realloc(arr,10*sizeof(int));
 if(tmp==NULL){
  free(arr);
  return 1;
 }
 arr=tmp;
 for(int i=5;i<10;i++)
 { 
  arr[i]=i+1;
 }
 for(int i=0;i<10;i++)
 {
  printf("%d ",arr[i]);
 }
 printf("\n");
 free(arr);
 return 0;
}
```

输出

```c
1 2 3 4 5 6 7 8 9 10
```

**为什么不直接这样写？**

```c
arr = realloc(arr, 10 * sizeof(int));
```

因为如果 `realloc()` 失败，它会返回 `NULL`。那么原来的 `arr` 地址就丢失了，造成内存泄漏。

推荐：

```c
int *tmp = realloc(arr, 10 * sizeof(int));
if (tmp != NULL)
{
    arr = tmp;
}
```

**重点：使用临时指针接收 realloc() 的返回值。**

**9.`free()`——释放动态内存**

1.作用：释放之前通过动态内存分配函数申请的内存。

2.函数原型

```c
#include <stdlib.h>
void free(void *ptr);
```

参数：

- `ptr`：需要释放的内存地址

返回值：

- 没有返回值

3.示例

```c
#include <stdio.h>
#include <stdlib.h>
int main(void)
{
 int *p=malloc(sizeof(int));
 if(p==NULL){
  return 1;
 }
 *p=100;
 printf("%d\n",*p);
 free(p);
 p=NULL;
 return 0;
}
```

**为什么要 free()？**

假设：

```c
int *p = malloc(100 * sizeof(int));
```

申请了 400 字节的内存。

如果使用结束后不释放：

```c
// 没有 free(p)
```

那么这块内存就无法通过原来的指针正常管理，可能造成内存泄漏。

如果程序不断申请内存而不释放，可能导致内存使用量不断增加。

**为什么 free() 后还要写 p = NULL？**

```c
free(p);
p = NULL;
```

`free(p)` 只是释放内存，并不会自动把指针变量 `p` 变成 `NULL`。

如果继续使用：

```c
printf("%d", *p);
```

就会产生严重问题。这种指针称为悬空指针（Dangling Pointer）。赋值为 `NULL` 可以减少误用风险。

**注意：**

- `free(NULL)` 是安全的，不会产生影响。
- 不要重复释放同一块已经释放的内存。
- 不要释放普通局部数组，例如 `int arr[10];`

#### 3.格式化字符串函数

**10.`snprintf()`——安全地格式化字符串**

1.作用：将格式化后的内容写入一个字符串数组，并限制最多写入的字节数。

可以把它理解成:

`printf()`是把内容输出到屏幕上。

`snprintf()`是把内容写入字符数组。

2.函数原型

```c
#incllude <stdio.h>
int snprintf(char *str,size_t size,const char *format,...);
```

参数：

- `str`:目标字符数组
- `size`:目标数组的总容量
- `format`:格式字符串
- `...`:需要输出的数据

返回值：

- 成功：返回本来需要写入的字符数量，不包括`\0`。
- 失败：返回负数。

3.示例

```c
#include <stdio.h>
int main(void)
{
 char buf[50];
 int age=20;
 snprintf(buf,sizeof(buf),"年龄：%d",age);
 printf("%s\n",buf);
 return 0;
}
```

输出

```c
年龄：20
```

```c
char buf[50];
```

定义了一个容量为 50 字节的数组。

```c
snprintf(buf, sizeof(buf), "年龄：%d", age);
```

这里：

```c
sizeof(buf)
```

得到数组总容量 50。`snprintf()` 最多写入 49 个有效字符，剩余一个位置用于存储 `\0`。因此，它能有效避免目标数组溢出。

4.`snprintf()`和`sprintf()`的区别

| 函数       | 特点                   |
| ---------- | ---------------------- |
| sprintf()  | 不限制写入长度         |
| snprintf() | 可以指定目标缓冲区大小 |

例如：

```c
char buf[10];
sprintf(buf, "hello world");
```

可能发生缓冲区溢出。

而：

```c
snprintf(buf, sizeof(buf), "hello world");
```

最多存储 9 个有效字符，并保证以 `\0` 结尾（当 size 大于 0 时）。

5.`sprintf()`的另一个重要用途：拼接路径

比如之前的 `ls` 程序，需要组合目录名和文件名。

可以这样写：

```c
char path[1024];
snprintf(path, sizeof(path), "%s/%s","/home/user", "test.txt");
printf("%s\n", path);
```

输出：

```
/home/user/test.txt
```

注意：如果 `snprintf()` 返回值大于等于缓冲区大小，说明结果被截断了。需要检查返回值，不能把被截断的路径直接当成完整路径使用。

**11.10 个函数的整体对比**

| 函数         | 主要作用             | 头文件   |
| ------------ | -------------------- | -------- |
| `strlen()`   | 获取字符串长度       | string.h |
| `strcmp()`   | 比较两个字符串       | string.h |
| `strcpy()`   | 复制字符串           | string.h |
| `strncpy()`  | 限制长度复制字符串   | string.h |
| `strtok()`   | 分割字符串           | string.h |
| `strdup()`   | 复制字符串并申请内存 | string.h |
| `malloc()`   | 动态申请内存         | stdlib.h |
| `realloc()`  | 调整动态内存大小     | stdlib.h |
| `free()`     | 释放动态内存         | stdlib.h |
| `snprintf()` | 格式化写入字符串     | stdio.h  |
