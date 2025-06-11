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
extern u64 g_mbox_pa;

#define HVC_STR_MAX 256UL
#define HVC_STR_MAX_PAGES 2UL

int hvc_is_host_only(u64 id)
{
  switch (id) {
  case HVC_DONATE:
  case HVC_PROTECT:
  case HVC_RELEASE:
  case HVC_VM_CREATE:
  case HVC_VM_RUN:
  case HVC_STATS:
  case HVC_OWNER:
  case HVC_TRACE:
    return 1;
  default:
    return 0;
  }
}

static int hvc_page_ok(struct vm *cur, u64 addr)
{
  if ((addr & (PAGE_SIZE - 1)) != 0) {
    return 0;
  }
  if (addr >= PMM_BASE && addr < PMM_BASE + PMM_SIZE) {
    return 1;
  }
  return s2_lookup(&cur->s2, addr) != 0;
}

static int hvc_str_ok(struct vm *cur, u64 ptr)
{
  u64 done = 0;
  u64 span = 0;
  u64 page = 0;

  if (ptr == 0) {
    return 0;
  }
  while (done < HVC_STR_MAX) {
    u64 p = (ptr + done) & PAGE_MASK;
    if (span == 0 || p != page) {
      if (span >= HVC_STR_MAX_PAGES) {
        return 0;
      }
      if (s2_lookup(&cur->s2, p) == 0) {
        return 0;
      }
      page = p;
      span++;
    }
    if (((const char *)ptr)[done] == '\0') {
      return 1;
    }
    done++;
  }
  return 0;
}

void hvc_dispatch(struct exc_frame *frame)
{
  u64 id = frame->x[0];
  u64 a1 = frame->x[1];
  u64 a2 = frame->x[2];
  struct vm *cur = vm_current();

  event_emit(EV_HVC, id, a1);

  if (cur->id != 0 && hvc_is_host_only(id)) {
    frame->x[0] = HVC_ERR_DENIED;
    return;
  }

  switch (id) {
  case HVC_VERSION:
    frame->x[0] = PKLITE_VERSION;
    break;

  case HVC_PUTC:
    pl011_putc((char)a1);
    frame->x[0] = 0;
    break;

  case HVC_PUTS:
    if (hvc_str_ok(cur, a1)) {
      pl011_puts((const char *)a1);
      frame->x[0] = 0;
    } else {
      policy_audit(a1 & PAGE_MASK, cur->id == 0 ? OWNER_HOST : OWNER_VM, PERM_R, 0);
      frame->x[0] = HVC_ERR_DENIED;
    }
    break;

  case HVC_PUTX:
    pl011_putx(a1);
    frame->x[0] = 0;
    break;

  case HVC_DONATE:
    if (!hvc_page_ok(cur, a1)) {
      frame->x[0] = HVC_ERR_BADARG;
      break;
    }
    policy_claim(a1 & PAGE_MASK, OWNER_VM, PERM_R | PERM_W);
    cur->donated++;
    event_emit(EV_VM, cur->id, a1);
    frame->x[0] = 0;
    break;

  case HVC_PROTECT:
    if (!hvc_page_ok(cur, a1)) {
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
    if (!hvc_page_ok(cur, a1)) {
      frame->x[0] = HVC_ERR_BADARG;
      break;
    }
    if (policy_release(a1 & PAGE_MASK, OWNER_HYP) != 0) {
      frame->x[0] = HVC_ERR_DENIED;
      break;
    }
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

  case HVC_STATS:
    if (a1 == 0) {
      frame->x[0] = pmm_free_pages();
    } else if (a1 == 1) {
      frame->x[0] = event_count();
    } else if (a1 == 2) {
      frame->x[0] = policy_denials();
    } else {
      frame->x[0] = mmio_traps();
    }
    break;

  case HVC_OWNER:
    if (!hvc_page_ok(cur, a1)) {
      frame->x[0] = HVC_ERR_BADARG;
      break;
    }
    frame->x[0] = policy_owner(a1 & PAGE_MASK);
    break;

  case HVC_TRACE:
    if (!hvc_str_ok(cur, a1)) {
      frame->x[0] = HVC_ERR_BADARG;
      break;
    }
    trace_mark((const char *)a1);
    frame->x[0] = 0;
    break;

  default:
    frame->x[0] = HVC_ERR_BADID;
    break;
  }
  (void)a2;
}
