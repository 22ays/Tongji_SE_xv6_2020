#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// 每一个进程运行的函数
// listen_fd: 当前进程读取数字的管道读端
void solve(int listen_fd) {
    int p;
    // 1. 读取管道中的第一个数，这一定是素数
    if (read(listen_fd, &p, sizeof(int)) <= 0) {
        exit(0); // 管道空了，进程退出
    }

    printf("prime %d\n", p);

    // 2. 创建一个新管道用于传给下一个进程
    int next_pipe[2];
    pipe(next_pipe);

    if (fork() == 0) {
        // 子进程(流水线的下一级)
        close(next_pipe[1]); // 子进程不需要向这个管道写数据
        close(listen_fd);    // 子进程不需要听上一级的管道
        solve(next_pipe[0]); // 递归调用
    } else {
        // 父进程(当前级的过滤器)
        close(next_pipe[0]); // 父进程不需要从这个新管道读数据
        
        int n;
        // 3. 从上一级管道持续读取数字
        while (read(listen_fd, &n, sizeof(int)) > 0) {
            // 4. 如果不能被当前素数 p 整除，就传给下一级
            if (n % p != 0) {
                write(next_pipe[1], &n, sizeof(int));
            }
        }
        
        close(listen_fd);    // 读完了，关闭
        close(next_pipe[1]); // 写完了，关闭。这会给下一级发一个 EOF (read 返回 0)
        wait(0);             // 必须等子进程退出了再退出
        exit(0);
    }
}

int main(int argc, char *argv[]) {
    int initial_pipe[2];
    pipe(initial_pipe);

    if (fork() == 0) {
        // 第一个阶段的进程
        close(initial_pipe[1]);
        solve(initial_pipe[0]);
    } else {
        // 主进程：负责把 2-35 灌入第一个管道
        close(initial_pipe[0]);
        for (int i = 2; i <= 35; i++) {
            write(initial_pipe[1], &i, sizeof(int));
        }
        close(initial_pipe[1]); // 灌完关闭，触发下游的 EOF
        wait(0);
        exit(0);
    }
    return 0;
}