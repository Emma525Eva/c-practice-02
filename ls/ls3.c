#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <time.h>
#include <stdint.h>
#include <pwd.h>
#include <grp.h>
#include <limits.h>
//设置一个全局错误标志
static int had_error = 0;
//结构体：保存ls命令
typedef struct
{
    int show_all;
    int long_format;
    int recursive;  // -R 递归遍历
    int sort_time;
    int reverse;    // -r 反向排序
    int show_inode;
    int show_blocks;// -s 显示磁盘块数
}Options;
// 保存一个文件的信息
typedef struct{
    char *name;     //文件名
    char *path;     //文件完整路径
    struct stat st; //文件属性
    int stat_valid; //属性是否获取成功
}FileInfo;
// 解析命令行参数
void parse_options(int argc,char *argv[],Options *options)
{
    int opt;
   while ((opt = getopt(argc, argv, "alRtris")) != -1) 
    {
        switch(opt)
        {
            case 'a':options->show_all=1;
            break;
            case 'l':options->long_format=1;
            break;
            case 'R':options->recursive=1;
            break;
            case 't':options->sort_time=1;
            break;
            case 'r':options->reverse=1;
            break;
            case 'i':options->show_inode=1;
            break;
            case 's':options->show_blocks=1;
            break;
            default:
            fprintf(stderr,"用法：%s [-alRtris][目录]\n",argv[0]);
            exit(EXIT_FAILURE);
           }
    }
}
// 判断是否应该显示当前目录项
int should_show(const char *filename,const Options *options)
{
    if(options->show_all)
    {
      return 1;
    }
    if(filename[0]=='.')
    {
      return 0;
    }
return 1;
}
// 字符串复制函数
char *copy_string(const char *source)
{
    size_t length=strlen(source)+1;
    char *copy=malloc(length);
    if(copy==NULL)
    {
        fprintf(stderr,"内存分配失败\n");
        had_error=1;
        return NULL;
    }
    memcpy(copy,source,length);
    return copy;
}
// 完整路径拼接函数
char *make_full_path(const char *directory,const char *filename)
{
    size_t dir_length=strlen(directory);
    size_t file_length=strlen(filename);
    int need_slash=(dir_length>0&&directory[dir_length-1]!='/');
    if(dir_length>SIZE_MAX-file_length||dir_length+file_length>SIZE_MAX-(size_t)need_slash-1)
   {
    fprintf(stderr,"文件路径过长\n");
    had_error=1;
    return NULL;
   }
   size_t total_length=dir_length+file_length+(size_t)need_slash+1;
   char *full_path=malloc(total_length);
   if(full_path==NULL)
   {
    fprintf(stderr,"内存分配失败\n");
    had_error=1;
    return NULL;
  }
   memcpy(full_path,directory,dir_length);
   size_t position =dir_length;
   if(need_slash)
   {
    full_path[position]='/';
    position++;
   } 
   memcpy(full_path+position,filename,file_length+1);
   return full_path;
    }
int add_file_info(FileInfo **files,size_t *count,size_t *capacity,const char *directory,const char *filename)
{
    //判断动态数组是否还有空位
    if(*count==*capacity)
    {
        size_t new_capacity;
        //计算扩容后的容量
        if(*capacity==0)
        {
          new_capacity=16;
        }
        else
    {
        if(*capacity>SIZE_MAX/2)
        {
            fprintf(stderr,"数组容量过大\n");
            had_error=1;
            return -1;
        }
        new_capacity=(*capacity)*2;
    }
    //检查内存大小是否会溢出
    if(new_capacity>SIZE_MAX/sizeof(FileInfo))
    {
        fprintf(stderr,"数组大小溢出\n");
        had_error=1;
        return -1;
    }
    //重新分配数组内存
    FileInfo *new_files=realloc(*files,new_capacity*sizeof(FileInfo));
    if(new_files==NULL)
    {
        fprintf(stderr,"动态数组内存分配失败\n");
        had_error=1;
        return -1;
    }
    *files=new_files;
    *capacity=new_capacity;
    }
    //获取下一个空闲位置
    FileInfo *file=&(*files)[*count];
    //复制文件名称
    file->name=copy_string(filename);
    if(file->name==NULL)
    {
      return -1;
    }
   //拼接文件完整路径
   file->path=make_full_path(directory,filename);
   if(file->path==NULL)
   {
    free(file->name);
    file->name=NULL;
    return -1;
   }
   //获取文件属性
   if(lstat(file->path,&file->st)==0)
   {
    file->stat_valid=1;
   }
    else
   {
    file->stat_valid=0;
    perror(file->path);
    had_error=1;
   }
   //已经成功保存一个文件
   (*count)++;
   return 0;
   }
   // 内存释放函数
void free_file_info(FileInfo *files,size_t count)
{
    if(files==NULL)
    {
      return ;
    }
    for(size_t i=0;i<count;i++)
    {
        free(files[i].name);
        free(files[i].path);
    }
    free(files);
}
// 判断文件是什么类型
const char *get_file_type(mode_t mode)
{
    if(S_ISDIR(mode))
    {
      return "目录";
    }
    if(S_ISREG(mode))
    {
      return "普通文件";
    }
    if(S_ISLNK(mode))
    {
      return "符号链接";
    }
    if(S_ISFIFO(mode))
    {
      return "管道";
    }
    if(S_ISSOCK(mode))
    {
      return "套接字";
    }
    return "未知类型";
}
//根据后缀名判断颜色
const char *get_extension_color(const char *filename)
{
    // 找到文件名中最后一个点
    const char *dot=strrchr(filename,'.');
    // 没有后缀名
    if(dot==NULL)
    {
        return "\033[0m";
    }
    // 图片文件：紫色
    if(strcmp(dot,".png")==0 || strcmp(dot,".jpg")==0 || strcmp(dot,".jpeg")==0)
    {
        return "\033[1;35m";
    }
    // 压缩文件：红色
    if(strcmp(dot,".zip")==0 || strcmp(dot,".tgz")==0 || strcmp(dot,".gz")==0 || strcmp(dot,".bz2")==0 || strcmp(dot,".xz")==0)
    {
        return "\033[1;31m";
    }
    // 其他文件：默认颜色
    return "\033[0m";
}
//根据文件类型和后缀名判断颜色
const char *get_file_color(const FileInfo *file)
{
    if(!file->stat_valid)
    {
      return "\033[0m";
    }
    mode_t mode=file->st.st_mode;
    //目录：蓝色
    if(S_ISDIR(mode))
    {
      return "\033[1;34m";
    }
    //符号链接：青色
    if(S_ISLNK(mode))
    {
      return "\033[1;36m";
    }
    //字符设备、块设备：黄色
    if(S_ISCHR(mode) || S_ISBLK(mode))
    {
        return "\033[1;33m";
    }
    //FIFO 管道：黄色
    if(S_ISFIFO(mode))
    {
      return "\033[1;33m";
    }
    //Socket：紫色
    if(S_ISSOCK(mode))
    {
      return "\033[1;35m";
    }
    //可执行文件：绿色
    if(mode&(S_IXUSR|S_IXGRP|S_IXOTH))
    {
      return "\033[32m";
    }
    //普通文件：根据后缀名判断颜色
    if(S_ISREG(mode))
    {
        //先判断文件后缀
        const char *extension_color=get_extension_color(file->name);
        if(strcmp(extension_color,"\033[0m")!=0)
        {
            return extension_color;
        }
        //没有执行权限的setuid/setgid文件：红色
        if((mode & (S_ISUID | S_ISGID))&& !(mode & (S_IXUSR | S_IXGRP | S_IXOTH)))
        {
            return "\033[1;31m";
        }
    }
    //其他类型:默认颜色
    return "\033[0m";
}
//文件权限字符串
void get_permissions(mode_t mode,char permissions[11])
{
    //第1位：文件类型
    if(S_ISDIR(mode))
    {
      permissions[0]='d';
    }
    else if(S_ISLNK(mode))
    {
      permissions[0]='l';
    }
    else if(S_ISCHR(mode))
    {
      permissions[0]='c';
    }
    else if(S_ISBLK(mode))
    {
      permissions[0]='b';
    }
    else if(S_ISFIFO(mode))
    {
      permissions[0]='p';
    }
    else if(S_ISSOCK(mode))
    {
      permissions[0]='s';
    }
    else
    {
      permissions[0]='-';
    }
    //第2～4位：所有者权限(所有者读取权限 所有者写入权限 所有者执行权限+setuid)
    permissions[1]=(mode & S_IRUSR)?'r':'-';
    permissions[2]=(mode & S_IWUSR)?'w':'-';
    if(mode & S_ISUID)
    {
      permissions[3]=(mode & S_IXUSR)?'s':'S';
    }
    else
    {
      permissions[3]=(mode & S_IXUSR)?'x':'-';
    }
    //第5～7位：所属组权限(所属组读取权限 所属组写入权限 所属组执行权限+setgid)
    permissions[4]=(mode & S_IRGRP)?'r':'-';
    permissions[5]=(mode & S_IWGRP)?'w':'-';
    if(mode & S_ISGID)
    {
      permissions[6]=(mode & S_IXGRP)?'s':'S';
    }
    else
    {
      permissions[6]=(mode & S_IXGRP)?'x':'-';
    }
    //第8～10位：其他用户权限(其他用户读取权限 其他用户写入权限 其他用户执行权限+sticky bit)
    permissions[7]=(mode & S_IROTH)?'r':'-';
    permissions[8]=(mode & S_IWOTH)?'w':'-';
    if(mode & S_ISVTX)
    {
      permissions[9]=(mode & S_IXOTH)?'t':'T';
    }
    else
    {
      permissions[9]=(mode & S_IXOTH)?'x':'-';
    }
    //字符串结束标志
    permissions[10]='\0';
}
//时间比较函数
int compare_files(const void *a,const void *b)
{
    const FileInfo *file_a=(const FileInfo *)a;
    const FileInfo *file_b=(const FileInfo *)b;
    //属性有效的文件排在前面
    if(file_a->stat_valid!=file_b->stat_valid)
    {
      return file_a->stat_valid?-1:1;
    }
    //两个文件属性都无效时，按照名称排序
    if(!file_a->stat_valid)
    {
      return strcmp(file_a->name,file_b->name);
    }
    if(file_a->st.st_mtime>file_b->st.st_mtime)
    {
      return -1;
    }
    if(file_a->st.st_mtime<file_b->st.st_mtime)
    {
      return 1;
    }
return strcmp(file_a->name,file_b->name);
}
//反转排序比较函数
int compare_names(const void *a,const void *b)
{
    const FileInfo *file_a=(const FileInfo *)a;
    const FileInfo *file_b=(const FileInfo *)b;
    return strcmp(file_a->name,file_b->name);
}
//输出文件类型
void print_file_info(const FileInfo *file,const Options *options)
{
    if(!file->stat_valid)
    {
        printf("%s\n",file->name);
        return;
    }
    if(options->show_inode)
    {
        printf("%-12llu",(unsigned long long)file->st.st_ino);
    }
    if(options->show_blocks)
    {
        printf("%-8llu",((unsigned long long)file->st.st_blocks+1ULL)/2ULL);
    }
    if(options->long_format)
    {
      char permissions[11];
      char time_string[32];
      struct tm time_info;
      get_permissions(file->st.st_mode,permissions);
      struct passwd *user=getpwuid(file->st.st_uid);
      struct group *group=getgrgid(file->st.st_gid);
      //保存用户名和组名
      char username_buffer[32];
      char groupname_buffer[32];
      const char *username;
      const char *groupname;
      //获取用户名，如果不存在则显示UID数字
      if(user!=NULL)
      {
        username=user->pw_name;
      }
      else
      {
        snprintf(username_buffer,sizeof(username_buffer),"%u",(unsigned int)file->st.st_uid);
        username=username_buffer;
      }
      //获取组名，如果不存在则显示GID数字
      if(group!=NULL)
      {
        groupname=group->gr_name;
      }
      else
      {
        snprintf(groupname_buffer,sizeof(groupname_buffer),"%u",(unsigned int)file->st.st_gid);
        groupname=groupname_buffer;
      }
      if(localtime_r(&file->st.st_mtime,&time_info)==NULL)
      {
        strcpy(time_string,"未知时间");
      }
      else if(strftime(time_string,sizeof(time_string),"%b %d %H:%M",&time_info)==0)
      {
        strcpy(time_string,"未知时间");
      }
      printf("%s ",permissions);//权限
      printf("%-3lu",(unsigned long)file->st.st_nlink);//硬链接数量
      printf("%-12s",username);//所有者
      printf("%-12s",groupname);//所有组
      printf("%-12lld",(long long)file->st.st_size);//文件大小
      printf("%-14s",time_string);//时间
    }
    //判断标准输出是否连接到终端
    const char *color="";
    const char *reset="";
    if(isatty(STDOUT_FILENO))
    {
        color=get_file_color(file);
        reset="\033[0m";
    }
    //输出文件名
    printf("%s%s%s",color,file->name,reset);
    //如果是软链接（符号链接），并且使用了-l参数
    if(options->long_format && file->stat_valid && S_ISLNK(file->st.st_mode))
    {
        char link_target[PATH_MAX];
        //读取软链接指向的目标路径
        ssize_t length=readlink(file->path,link_target,sizeof(link_target)-1);
        if(length==-1)
        {
            perror(file->path);
            had_error=1;
        }
        else
        {
            //readlink不会自动添加字符串结束符
            link_target[length]='\0';
            //输出箭头和目标路径
            printf(" -> %s",link_target);
        }
    }
    //换行
    printf("\n");
}
// 读取并显示一个目录
void list_directory(const char *path,const Options*options)
{
    DIR *dir;
    struct dirent *entry;
    //打开目录
    dir=opendir(path);
    if(dir==NULL)
    {
        perror(path);
        had_error=1;
        return;
    }
    //初始化动态数组
    FileInfo *files=NULL;
    size_t count=0;
    size_t capacity=0;
    //读取目录
    while(1)
    {
        errno=0;
        entry=readdir(dir);
        if(entry==NULL)
        {
            if(errno!=0)
            {
              perror("readdir");
              had_error=1;
            }
              break;
        }
    
    //判断是否显示当前文件
    if(!should_show(entry->d_name,options))
    {
      continue;
    }
    //保存文件信息
    if(add_file_info(&files,&count,&capacity,path,entry->d_name)==-1)
    {
        had_error=1;
        break;
    }     
    }  
    //关闭目录
    if(closedir(dir)==-1)
    {
      perror("closedir");
      had_error=1;
    }
      //输出目录名称
    printf("%s:\n",path);
    //确定排序规则
    if(count>1)
    {
        if(options->sort_time)
        {
            //-t:按照修改时间从新到旧
            qsort(files,count,sizeof(FileInfo),compare_files);
        }
        else{
            //默认：按照文件名称升序
            qsort(files,count,sizeof(FileInfo),compare_names);
        }
    }
    //-r：反转当前排序结果
    if(options->reverse)
    {
        for(size_t i=0;i<count/2;i++)
        {
            FileInfo temp=files[i];
            files[i]=files[count-1-i];
            files[count-1-i]=temp;
        }
    }
    //输出排序后的文件
    //输出当前目录中的文件
    for(size_t i=0;i<count;i++)
    {
     print_file_info(&files[i],options);
     }
     //-R:遍历子目录
     if(options->recursive)
     {
        for(size_t i=0;i<count;i++)
        {
            //跳过当前目录和上一级目录
            if(strcmp(files[i].name,".")==0||strcmp(files[i].name,"..")==0)
            {
                continue;
            }
            //跳过属性获取失败的文件
            if(!files[i].stat_valid)
            {
                continue;
            }
            //只递归进入真正的目录
            if(S_ISDIR(files[i].st.st_mode))
            {
                printf("\n");
                list_directory(files[i].path,options);
            }
        }
     }
     //释放当前目录的文件信息
     free_file_info(files,count);
} 
// 处理用户输入的路径
void list_path(const char *path,const Options *options)
{
    struct stat file_info;
    // 获取路径对应的文件属性
    if(lstat(path,&file_info)==-1)
    {
        perror(path);
        had_error=1;
        return;
    }
    // 判断路径是目录还是普通文件
    if(S_ISDIR(file_info.st_mode))
    {
       list_directory(path,options);
    }
    else
       {
        //如果是普通文件或其他文件类型
        FileInfo file;
        file.name=copy_string(path);
        if(file.name==NULL)
        {
            had_error=1;
            return;
        }
        file.path=copy_string(path);
        if(file.path==NULL)
        {
            free(file.name);
            had_error=1;
            return;
        }
        file.st=file_info;
        file.stat_valid=1;
        print_file_info(&file,options);
        free(file.name);
        free(file.path);
       }
}
int main(int argc,char *argv[])
{
    // 初始化所有选项
    Options options={0};
    //解析命令行参数
    parse_options(argc,argv,&options);
    // 没有指定路径时就读取当前目录
    if(optind==argc)
    {
      list_path(".",&options);
    }
    else
      {
        for(int i=optind;i<argc;i++)
        {
          list_path(argv[i],&options);
        }
      }
      return had_error ? EXIT_FAILURE : EXIT_SUCCESS;
}