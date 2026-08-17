#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

// 辅助函数：从路径中提取纯文件名
// 例如：从 "a/b/c" 中提取出 "c"
char* get_fname(char *path) {
  char *p;
  // 从后往前找第一个斜杠
  for(p=path+strlen(path); p >= path && *p != '/'; p--)
    ;
  p++;
  return p;
}

void find(char *path, char *target) {
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  // 1. 打开路径
  if((fd = open(path, 0)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  // 2. 获取该路径的状态信息
  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  // 3. 根据文件类型处理
  switch(st.type){
    case T_FILE:
      // 如果是文件，对比文件名（不含路径部分）是否匹配
      if(strcmp(get_fname(path), target) == 0){
        printf("%s\n", path);
      }
      break;

    case T_DIR:
      // 如果是目录，准备遍历其中的每一项
      if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
        printf("find: path too long\n");
        break;
      }
      strcpy(buf, path);
      p = buf+strlen(buf);
      *p++ = '/'; // 在路径后加一个斜杠，方便拼接子文件名

      while(read(fd, &de, sizeof(de)) == sizeof(de)){
        // 忽略无效项
        if(de.inum == 0)
          continue;
        
        // --- 重点：跳过 "." 和 ".." 防止无限递归 ---
        if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0)
          continue;

        // 拼接子文件路径：buf = "path/filename"
        memmove(p, de.name, DIRSIZ);
        p[DIRSIZ] = 0; // 确保字符串以 \0 结尾
        
        // 递归查找
        find(buf, target);
      }
      break;
  }
  close(fd);
}

int main(int argc, char *argv[]) {
  if(argc < 3){
    fprintf(2, "Usage: find <path> <filename>\n");
    exit(1);
  }
  find(argv[1], argv[2]);
  exit(0);
}