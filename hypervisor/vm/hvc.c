#include "pklite.h"
#include "hvc.h"
#include "vm.h"
#include "log.h"
#include "mm.h"
#include "policy.h"
#include "event.h"
#include "dev.h"
#include "irq.h"

static u64 g_mbox;
static u64 g_mbox_count;
static u64 g_host_l1_hook;

void hvc_dispatch(struct exc_frame *frame)
{
  u64 id = frame->x[0];
  u64 a1 = frame->x[1];
  u64 a2 = frame->x[2];
  struct vm *cur = vm_current();

  event_emit(EV_HVC, id, a1);

  switch (id) {
  case HVC_VERSION:
    frame->x[0] = PKLITE_VERSION;
    break;

  case HVC_PUTC:
    pl011_putc((char)a1);
    frame->x[0] = 0;
    break;

  case HVC_PUTS:
    if (policy_check(a1 & PAGE_MASK, cur->id == 0 ? OWNER_HOST : OWNER_VM, PERM_R)) {
      pl011_puts((const char *)a1);
      frame->x[0] = 0;
    } else {
      policy_audit(a1 & PAGE_MASK, OWNER_HOST, PERM_R, 0);
      frame->x[0] = HVC_ERR_DENIED;
    }
    break;

  case HVC_PUTX:
    pl011_putx(a1);
    frame->x[0] = 0;
    break;

  case HVC_DONATE:
    if (a1 < PMM_BASE || a1 >= PMM_BASE + PMM_SIZE) {
      frame->x[0] = HVC_ERR_BADARG;
      break;
    }
    policy_claim(a1 & PAGE_MASK, OWNER_VM, PERM_R | PERM_W);
    cur->donated++;
    event_emit(EV_VM, cur->id, a1);
    frame->x[0] = 0;
    break;

  case HVC_PROTECT:
    if (a1 < PMM_BASE || a1 >= PMM_BASE + PMM_SIZE) {
      frame->x[0] = HVC_ERR_BADARG;
      break;
    }
    policy_claim(a1 & PAGE_MASK, OWNER_HYP, PERM_R | PERM_W);
    s2_unmap_page(&vm_get(0)->s2, a1 & PAGE_MASK);
    s2_flush();
    policy_audit(a1 & PAGE_MASK, OWNER_HYP, PERM_R | PERM_W, 1);
    frame->x[0] = 0;
    break;

  case HVC_RELEASE:
    policy_release(a1 & PAGE_MASK, OWNER_HYP);
    s2_map_page(&vm_get(0)->s2, a1 & PAGE_MASK, a1 & PAGE_MASK, S2_AP_RW);
    s2_flush();
    frame->x[0] = 0;
    break;

  case HVC_VM_CREATE:
    frame->x[0] = (vm_create(1, a1, a2, g_mbox_pa) == 0) ? 0 : HVC_ERR_STATE;
    break;

  case HVC_VM_RUN: {
    struct vm *pvm = vm_get(1);
    if (pvm == (struct vm *)0 || vm_start(1) != 0) {
      frame->x[0] = HVC_ERR_STATE;
      break;
    }
    frame->x[0] = 0;
    vm_switch_to(frame, pvm);
    return;
  }

  case HVC_MBOX_SEND:
    g_mbox = a1;
    g_mbox_count++;
    event_emit(EV_VM, cur->id, a1);
    frame->x[0] = 0;
    break;

  case HVC_MBOX_RECV:
    frame->x[0] = g_mbox;
    break;

  case HVC_YIELD:
    event_emit(EV_SCHED, cur->id, 0);
    frame->x[0] = 0;
    break;

  case HVC_EXIT:
    if (cur->id != 0) {
      vm_stop(cur->id);
      vm_switch_to(frame, vm_get(0));
      return;
    }
    pl011_puts("pklite: host exited\n");
    for (;;) {
      asm volatile("wfe");
    }
    break;




  default:
    frame->x[0] = HVC_ERR_BADID;
    break;
  }
  (void)a2;
}
