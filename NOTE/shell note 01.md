# shell note 01

#### 1.函数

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