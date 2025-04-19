#include "pklite.h"
#include "hvc.h"
#include "vm.h"
#include "log.h"
#include "event.h"

extern u64 g_el1_l1[512];
extern char __image_start[];
extern char __rodata_end[];
extern u64 g_secret_pa;
extern u64 g_mbox_pa;

static struct vm g_vms[MAX_VMS];
static struct vm *g_current;
static u64 g_vm_count;

void vm_subsystem_init(void)
{
  memset(g_vms, 0, sizeof(g_vms));
  g_vms[0].used = 1;
  g_vms[0].id = 0;
  g_vms[0].state = VM_RUNNING;
  s2_init(&g_vms[0].s2, 0);
  g_current = &g_vms[0];
  g_vm_count = 1;
}

struct vm *vm_get(u64 id)
{
  u64 i;
  for (i = 0; i < MAX_VMS; i++) {
    if (g_vms[i].used && g_vms[i].id == id) {
      return &g_vms[i];
    }
  }
  return (struct vm *)0;
}

struct vm *vm_current(void) { return g_current; }

u64 vm_count(void) { return g_vm_count; }

static void vcpu_from_frame(struct vcpu *v, const struct exc_frame *f)
{
  memcpy(v->x, f->x, sizeof(v->x));
  v->sp_el0 = f->sp_el0;
  v->sp_el1 = f->sp_el1;
  v->elr = f->elr;
  v->spsr = f->spsr;
}

static void frame_from_vcpu(struct exc_frame *f, const struct vcpu *v)
{
  memcpy(f->x, v->x, sizeof(v->x));
  f->sp_el0 = v->sp_el0;
  f->sp_el1 = v->sp_el1;
  f->elr = v->elr;
  f->spsr = v->spsr;
}

struct vcpu *vm_host_vcpu(void)
{
  return &g_vms[0].vcpu;
}

int vm_create(u64 id, u64 entry, u64 stack, u64 mbox_pa)
{
  u64 i;
  struct vm *vm = (struct vm *)0;

  if (vm_get(id) != (struct vm *)0) {
    return -1;
  }
  for (i = 1; i < MAX_VMS; i++) {
    if (!g_vms[i].used) {
      vm = &g_vms[i];
      break;
    }
  }
  if (vm == (struct vm *)0) {
    return -1;
  }

  memset(vm, 0, sizeof(*vm));
  vm->used = 1;
  vm->id = id;
  vm->state = VM_CREATED;
  vm->entry = entry;
  vm->stack = stack;
  vm->mbox_pa = mbox_pa;
  s2_init(&vm->s2, id);

  s2_map_range(&vm->s2, (u64)__image_start, (u64)__image_start,
               (u64)__rodata_end - (u64)__image_start, S2_AP_RO);
  s2_map_page(&vm->s2, (u64)g_el1_l1 & PAGE_MASK,
              (u64)g_el1_l1 & PAGE_MASK, S2_AP_RO);
  s2_map_page(&vm->s2, stack, stack, S2_AP_RW);
  s2_map_page(&vm->s2, mbox_pa, mbox_pa, S2_AP_RW);
  s2_flush();

  vm->vcpu.elr = entry;
  vm->vcpu.spsr = 0x3c5UL;
  vm->vcpu.sp_el1 = stack + PAGE_SIZE;
  vm->vcpu.ttbr0 = (u64)g_el1_l1;
  vm->vcpu.running = 1;
  vm->vcpu.x[0] = g_secret_pa;
  vm->vcpu.x[1] = g_mbox_pa;

  g_vm_count++;
  event_emit(EV_VM, id, entry);
  return 0;
}

int vm_start(u64 id)
{
  struct vm *vm = vm_get(id);
  if (vm == (struct vm *)0 || vm->state == VM_DEAD) {
    return -1;
  }
  vm->state = VM_RUNNING;
  return 0;
}

int vm_stop(u64 id)
{
  struct vm *vm = vm_get(id);
  if (vm == (struct vm *)0) {
    return -1;
  }
  vm->state = VM_DEAD;
  return 0;
}

void vm_set_current(struct vm *vm) { g_current = vm; }

void vm_switch_to(struct exc_frame *frame, struct vm *to)
{
  struct vm *from = g_current;

  vcpu_from_frame(&from->vcpu, frame);
  if (from->state != VM_DEAD) {
    from->state = VM_READY;
  }

  frame_from_vcpu(frame, &to->vcpu);

  asm volatile("msr vttbr_el2, %0" ::"r"(s2_root(&to->s2) | (to->id << 48)));
  asm volatile("isb");
  s2_flush();

  g_current = to;
  to->state = VM_RUNNING;
  event_emit(EV_SCHED, from->id, to->id);
}
