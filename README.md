# Tongji_SE_xv6_2020

同济大学操作系统课程实验 · MIT 6.S081（xv6-labs-2020）全套解答。

每个实验对应一个独立分支，实验代码与提交记录均在对应分支上。

## 分支 ↔ 实验 对应关系

| 分支 | 实验 | 内容 |
|------|------|------|
| `util` | Lab 1 | Utilities（Unix 工具集） |
| `syscall` | Lab 2 | System calls（系统调用） |
| `pgtbl` | Lab 3 | Page tables（页表） |
| `traps` | Lab 4 | Traps（陷阱与中断） |
| `lazy` | Lab 5 | Lazy allocation（惰性内存分配） |
| `cow` | Lab 6 | Copy-on-write（写时复制 fork） |
| `thread` | Lab 7 | Multithreading（多线程） |
| `lock` | Lab 8 | Locks（锁） |
| `fs` | Lab 9 | File system（文件系统） |
| `mmap` | Lab 10 | Mmap（内存映射） |
| `net` | Lab 11 | Networking（网络驱动） |

## 构建与运行

```bash
git checkout <分支名>   # 切换到目标实验的分支
make qemu               # 编译并启动 xv6
make grade              # 运行该实验的官方评分脚本
```
