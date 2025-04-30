#include "pklite.h"
#include "hvc.h"
#include "vm.h"
#include "log.h"
#include "policy.h"
#include "event.h"
#include "irq.h"
#include "dev.h"

#define EC_HVC64   0x16
#define EC_IABT_LOW 0x20
#define EC_DABT_LOW 0x24

void exception_dispatch(struct exc_frame *frame)
{
  u64 ec = (frame->esr >> 26) & 0x3fUL;
  u64 from_el1 = (frame->spsr & 0xfUL) == 0x5UL;

  if (ec == EC_HVC64 && from_el1) {
    hvc_dispatch(frame);
    return;
  }

  if (ec == EC_DABT_LOW || ec == EC_IABT_LOW) {
    u64 page = frame->far & PAGE_MASK;
    struct vm *cur = vm_current();
    u64 owner = (cur->id == 0) ? OWNER_HOST : OWNER_VM;

    pl011_puts("pklite: stage2 fault vm=");
    pl011_putd(cur->id);
    pl011_puts(" far=");
    pl011_putx(frame->far);
    pl011_puts(" denied\n");

    policy_audit(page, owner, PERM_R | PERM_W, 0);
    event_emit(EV_Fault, frame->far, frame->esr);
    frame->elr += 4;
    return;
  }

  pl011_puts("pklite: unhandled exception ec=");
  pl011_putx(ec);
  pl011_puts(" esr=");
  pl011_putx(frame->esr);
  pl011_puts("\n");
  frame->elr += 4;
}
