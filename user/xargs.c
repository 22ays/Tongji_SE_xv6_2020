#include "kernel/types.h"
#include "kernel/param.h" // 包含 MAXARG 的定义
#include "user/user.h"

int main(int argc, char *argv[]) {
  // xargs 的参数至少得有一个要执行的命令
  if (argc < 2) {
    fprintf(2, "Usage: xargs <command> [args...]\n");
    exit(1);
  }

  // params 数组用来存放 exec 真正要用到的参数
  // MAXARG 是 xv6 定义的最大参数数量（通常是 32）
  char *params[MAXARG];
  int i;

  // 1. 先把 xargs 后面的初始参数考进去
  // 例如：xargs echo hello -> params[0]="echo", params[1]="hello"
  for (i = 1; i < argc; i++) {
    params[i - 1] = argv[i];
  }

  char buf[512]; // 用来存储从 stdin 读到的一行
  char ch;
  int n = 0;

  // 2. 循环从标准输入(fd 0)读取字符
  while (read(0, &ch, 1) > 0) {
    if (ch == '\n') {
      // 读到换行符，说明一行结束了
      buf[n] = 0; // 变成 C 风格字符串

      // 3. 把这一行作为最后一个参数
      params[argc - 1] = buf; 
      params[argc] = 0; // exec 要求参数数组以空指针结尾

      // 4. 创建子进程执行命令
      if (fork() == 0) {
        exec(params[0], params);
        // 如果 exec 失败，打印错误并退出
        fprintf(2, "xargs: exec %s failed\n", params[0]);
        exit(1);
      }
      
      // 父进程等待子进程完成，再处理下一行
      wait(0);
      n = 0; // 重置缓冲区准备读下一行
      
    } else {
      // 没读到换行符，继续存入 buf
      if (n < sizeof(buf) - 1) {
        buf[n++] = ch;
      }
    }
  }

  exit(0);
}