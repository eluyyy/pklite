#ifndef PKLITE_VM_H
#define PKLITE_VM_H

#include "pklite.h"
#include "mm.h"

enum vm_state {
  VM_FREE = 0,
  VM_CREATED,
  VM_READY,
  VM_RUNNING,
  VM_DEAD
};

struct vcpu {
  u64 x[31];
  u64 sp_el0;
  u64 sp_el1;
  u64 elr;
  u64 spsr;
  u64 ttbr0;
  u64 tcr;
  u64 mair;
  u64 running;
  u64 id;
};

struct vm {
  u64              id;
  u64              state;
  struct s2_ctx    s2;
  struct vcpu      vcpu;
  u64              stack;
  u64              entry;
  u64              mbox_ipa;
  u64              mbox_pa;
  u64              donated;
    int            used;
};

void         vm_subsystem_init(void);
struct vm   *vm_alloc(void);
struct vm   *vm_get(u64 id);
struct vm   *vm_current(void);
int          vm_create(u64 id, u64 entry, u64 stack, u64 mbox_pa);
int          vm_start(u64 id);
int          vm_stop(u64 id);
void         vm_set_current(struct vm *vm);
void         vm_switch_to(struct exc_frame *frame, struct vm *to);
struct vcpu *vm_host_vcpu(void);
u64          vm_count(void);

#endif
