#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  // 1. 检查参数数量
  // argc 是参数个数，argv[0] 是程序名 "sleep"，argv[1] 应该是时间
  if(argc < 2){
    // 如果用户没传参数，打印错误信息到文件描述符 2 (stderr)
    fprintf(2, "Usage: sleep <ticks>\n");
    exit(1); // 异常退出
  }

  //将字符串参数转换为整数
  // atoi 是 xv6 提供的库函数，定义在 user/ulib.c 中
  int ticks = atoi(argv[1]);

  //调用系统调用 sleep
  //这个 sleep 函数声明在 user/user.h 中，底层会通过汇编触发 ecall 进入内核
  if(sleep(ticks) < 0){
    fprintf(2, "sleep: system call failed\n");
    exit(1);
  }

  //退出程序
  exit(0);
}