// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;


struct spinlock ref_lock;       
int ref_count[PHYSTOP / PGSIZE]; 
void
kinit()
{
  initlock(&kmem.lock, "kmem");
  initlock(&ref_lock, "ref");     
  

  acquire(&ref_lock);
  for(int i = 0; i < PHYSTOP/PGSIZE; i++)
    ref_count[i] = 1;
  release(&ref_lock);

  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE)
    kfree(p);
}

void
incref(uint64 pa)
{
  acquire(&ref_lock);
  if(pa >= PHYSTOP || ref_count[pa/PGSIZE] < 1)
    panic("incref");
  ref_count[pa/PGSIZE]++;
  release(&ref_lock);
}

int
getref(uint64 pa)
{
  int count;
  acquire(&ref_lock);
  count = ref_count[pa/PGSIZE];
  release(&ref_lock);
  return count;
}


void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // 引用计数处理逻辑
  acquire(&ref_lock);
  if(ref_count[(uint64)pa / PGSIZE] < 1)
    panic("kfree_ref");
  
  ref_count[(uint64)pa / PGSIZE] -= 1;
  if(ref_count[(uint64)pa / PGSIZE] > 0){
    release(&ref_lock);
    return;
  }
  release(&ref_lock);

  memset(pa, 1, PGSIZE);
  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r){
    memset((char*)r, 5, PGSIZE); // fill with junk
    // 分配时将引用计数设为 1
    acquire(&ref_lock);
    ref_count[(uint64)r / PGSIZE] = 1;
    release(&ref_lock);
  }
  return (void*)r;
}