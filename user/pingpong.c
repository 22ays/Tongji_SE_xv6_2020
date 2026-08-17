#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  // 定义两个管道，每个管道有 2 个文件描述符 [0]读, [1]写
  int p1[2], p2[2];
  
  // 创建管道
  pipe(p1); 
  pipe(p2);

  char buf[1]; // 用于传输的一个字节数据

  if (fork() == 0) {
    // 子进程
    // 从管道 1 读取父进程发来的字节
    read(p1[0], buf, 1);
    printf("%d: received ping\n", getpid());

    // 通过管道 2 向父进程回传一个字节
    write(p2[1], buf, 1);

    close(p1[0]);
    close(p2[1]);
    exit(0);

  } else {
    // 父进程
    // 通过管道 1 向子进程发送一个字节
    write(p1[1], "a", 1);

    // 从管道 2 等待并读取子进程的回传
    read(p2[0], buf, 1);
    printf("%d: received pong\n", getpid());

    close(p1[1]);
    close(p2[0]);
    exit(0);
  }
}