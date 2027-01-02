# note 2

### 1.`execvp`

`execvp(argv[0],argv);`

**`execvp`的作用是：用新的程序替换当前子进程的代码和数据。**

参数含义：

- `argv[0]`：要执行的程序名，例如`ls`，`grep`；
- `argv`：传给新程序的参数数组。

例如输入：

```b
ls -l /home
```

参数数组通常是：

```
argv[0]="ls";
argv[1]="-l";
argv[2]="/home";
argv[3]=NULL;
```

调用

```c
execvp(argv[0],argv);
```

相当于执行：

```b
ls -l /home
```

`execvp`中的`p`表示会根据`PATH`环境变量查找程序。例如只写`ls`，它会自动查找`/user/bin/ls`。

### 2.

```c
 //父进程等待子进程结束
    int status;
    pid_t result;
    do{
        result=waitpid(pid,&status,0);
    }while(result==-1 && errno==EINTR);
    if(result==-1){
        perror("waitpid");
        return;
    }
```

```c
while (result == -1 && errno == EINTR);
```

如果 `waitpid()` 被信号中断，可以重新尝试等待，而不是直接认为执行失败。