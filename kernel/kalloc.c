// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

#define SUPERPAGE_SIZE (2*1024*1024) // 2 MB
#define NSUPER 8  // number of 2MB superpages you want to reserve
static char* superpages[NSUPER];   // array of pointers to 2MB chunks
static int nsuper = 0;             // number of free superpages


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

void
kinit()
{
  initlock(&kmem.lock, "kmem");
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

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}


int superpages_used[8]; // 0 = free, 1 = used

void
superinit(void) {
  for(int i = 0; i < 8; i++){
    superpages[i] = kalloc(); // allocate 2MB each; may need contiguous memory
    if(superpages[i] == 0)
      panic("superinit: out of memory");
    superpages_used[i] = 0;
  }
}

char* superalloc(void) {
    if(nsuper <= 0)
        return 0;    // returning NULL if none
    nsuper--;
    return superpages[nsuper];
}


void
superfree(char *pa){
  for(int i = 0; i < 8; i++){
    if(superpages[i] == pa){
      superpages_used[i] = 0;
      return;
    }
  }
  panic("superfree: invalid address");
}
