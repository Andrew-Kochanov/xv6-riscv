#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

extern struct proc proc[NPROC];
extern struct spinlock wait_lock;

uint64
sys_ps_listinfo(void)
{
  struct procinfo *plist;
  int lim;
  int count = 0;
  int written = 0;

  argaddr(0, (uint64*)&plist);
  argint(1, &lim);

  if (plist == 0 || lim < 0)
    return -1;

  struct proc *me = myproc();

  for (struct proc *p = proc; p < &proc[NPROC]; p++) {
    acquire(&wait_lock);
    acquire(&p->lock);
    if (p->state == UNUSED || p->state == USED) {
      release(&p->lock);
      release(&wait_lock);
      continue;
    }

    struct procinfo pi;
    pi.pid   = p->pid;
    safestrcpy(pi.name, p->name, sizeof(pi.name));
    pi.state = p->state;

    struct proc *q = p->parent;

    release(&p->lock);

    if (q) {
      acquire(&q->lock);
      pi.ppid = q->pid;
      release(&q->lock);
    } else {
      pi.ppid = 0;
    }

    release(&wait_lock);

    count++;

    if (written < lim) {
      uint64 dst = (uint64)plist + (uint64)written * sizeof(struct procinfo);
      if (copyout(me->pagetable, me->sz, dst,
                  (char*)&pi, sizeof(pi)) < 0)
        return -1;
      written++;
    }
  }

  return (count > lim) ? count : written;
}