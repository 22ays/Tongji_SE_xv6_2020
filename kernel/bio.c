#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "riscv.h"     // 必须包含这个来修复 pagetable_t 报错
#include "defs.h"
#include "fs.h"
#include "buf.h"

#define NBUCKET 13
#define HASH(blockno) (blockno % NBUCKET)

struct {
  struct buf buf[NBUF];
  struct spinlock lock;
  struct {
    struct spinlock lock;
    struct buf head;
  } bucket[NBUCKET];
} bcache;

void
binit(void)
{
  initlock(&bcache.lock, "bcache_eviction"); // 初始化全局锁

  for(int i = 0; i < NBUCKET; i++){
    initlock(&bcache.bucket[i].lock, "bcache_bucket");
    bcache.bucket[i].head.next = 0;
  }

  for(struct buf *b = bcache.buf; b < bcache.buf + NBUF; b++){
    initsleeplock(&b->lock, "buffer");
    b->refcnt = 0;
    b->timestamp = 0;
    b->next = bcache.bucket[0].head.next;
    bcache.bucket[0].head.next = b;
  }
}

// 在缓冲区缓存中查找块 (dev, blockno)。如果不存在则分配一个。
// 无论哪种情况，返回时缓冲区都处于“已上睡眠锁”状态。
static struct buf*
bget(uint dev, uint blockno)
{
  struct buf *b;
  int h = HASH(blockno);

  // 1.快速路径：只拿目标桶的锁，在该桶内查找。
  acquire(&bcache.bucket[h].lock);
  for(b = bcache.bucket[h].head.next; b; b = b->next){
    if(b->dev == dev && b->blockno == blockno){
      b->refcnt++;
      release(&bcache.bucket[h].lock);
      acquiresleep(&b->lock);
      return b;
    }
  }
  release(&bcache.bucket[h].lock);

  // 2.未命中：拿全局锁串行化驱逐流程（同一时刻只有一个 CPU 在找 victim，
  acquire(&bcache.lock);

  // 二次检查：等全局锁期间，别的 CPU 可能已把该块装入桶 h。
  acquire(&bcache.bucket[h].lock);
  for(b = bcache.bucket[h].head.next; b; b = b->next){
    if(b->dev == dev && b->blockno == blockno){
      b->refcnt++;
      release(&bcache.bucket[h].lock);
      release(&bcache.lock);
      acquiresleep(&b->lock);
      return b;
    }
  }
  release(&bcache.bucket[h].lock);

  // 3.扫描所有桶，找 refcnt==0 且 timestamp 最小的 victim。
  struct buf *victim = 0;
  struct buf *victim_prev = 0;   // victim 所在桶中指向它的前驱
  int victim_bucket = -1;
  uint min_ticks = 0xffffffff;

  for(int i = 0; i < NBUCKET; i++){
    acquire(&bcache.bucket[i].lock);
    int found_better = 0;
    for(struct buf *prev = &bcache.bucket[i].head; prev->next; prev = prev->next){
      if(prev->next->refcnt == 0 && prev->next->timestamp < min_ticks){
        min_ticks = prev->next->timestamp;
        victim = prev->next;
        victim_prev = prev;
        found_better = 1;
      }
    }
    if(found_better){
      if(victim_bucket != -1)
        release(&bcache.bucket[victim_bucket].lock);
      victim_bucket = i;          // 保持桶 i 的锁
    } else {
      release(&bcache.bucket[i].lock);
    }
  }

  if(victim == 0)
    panic("bget: no buffers");

  // 4. 把 victim 从原桶移到桶 h。全程握着全局锁，故可安全地先拿桶 h 的锁、
  //    再放原桶锁。先把新身份写进 victim，再挂入新桶，保证任何时刻都不会
  //    被别的 CPU 按“旧 blockno”重新命中。
  if(victim_bucket != h){
    acquire(&bcache.bucket[h].lock);
    victim_prev->next = victim->next;          // 从原桶摘除
    release(&bcache.bucket[victim_bucket].lock);

    victim->dev = dev;
    victim->blockno = blockno;
    victim->valid = 0;
    victim->refcnt = 1;

    victim->next = bcache.bucket[h].head.next; // 挂入新桶
    bcache.bucket[h].head.next = victim;
    release(&bcache.bucket[h].lock);
  } else {
    victim->dev = dev;
    victim->blockno = blockno;
    victim->valid = 0;
    victim->refcnt = 1;
    release(&bcache.bucket[victim_bucket].lock);
  }

  // 5. 释放全局锁。此时手中已无任何自旋锁，可以安全睡眠。
  release(&bcache.lock);

  acquiresleep(&victim->lock);
  return victim;
}

// 返回一个已锁定的、包含指定块内容的缓冲区
struct buf*
bread(uint dev, uint blockno)
{
  struct buf *b;
  b = bget(dev, blockno);
  if(!b->valid) {
    virtio_disk_rw(b, 0);
    b->valid = 1;
  }
  return b;
}

// 将缓冲区内容写回磁盘。必须处于锁定状态
void
bwrite(struct buf *b)
{
  if(!holdingsleep(&b->lock)) panic("bwrite");
  virtio_disk_rw(b, 1);
}

// 释放缓冲区
void
brelse(struct buf *b)
{
  if(!holdingsleep(&b->lock)) panic("brelse");
  releasesleep(&b->lock);

  int h = HASH(b->blockno);
  acquire(&bcache.bucket[h].lock);
  b->refcnt--;
  if (b->refcnt == 0) {
    b->timestamp = ticks;
  }
  release(&bcache.bucket[h].lock);
}

void
bpin(struct buf *b) {
  int h = HASH(b->blockno);
  acquire(&bcache.bucket[h].lock);
  b->refcnt++;
  release(&bcache.bucket[h].lock);
}

void
bunpin(struct buf *b) {
  int h = HASH(b->blockno);
  acquire(&bcache.bucket[h].lock);
  b->refcnt--;
  release(&bcache.bucket[h].lock);
}