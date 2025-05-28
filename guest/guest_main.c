#include "pklite.h"
#include "hvc.h"

static u64 hvc3(u64 id, u64 a1, u64 a2)
{
  register u64 x0 asm("x0") = id;
  register u64 x1 asm("x1") = a1;
  register u64 x2 asm("x2") = a2;
  asm volatile("hvc #0" : "+r"(x0) : "r"(x1), "r"(x2) : "memory");
  return x0;
}

static void print(const char *s) { hvc3(HVC_PUTS, (u64)s, 0); }
static void printx(u64 v) { hvc3(HVC_PUTX, v, 0); }

void guest_main(u64 secret_pa, u64 mbox_pa)
{
  u64 value;

  print("vm1: protected vm running in its own stage2\n");

  value = *(volatile u64 *)secret_pa;
  print("vm1: attempted host secret read = ");
  printx(value);
  print(" (denied path)\n");

  value = *(volatile u64 *)mbox_pa;
  print("vm1: mailbox page mapped value = ");
  printx(value);
  print("\n");

  hvc3(HVC_MBOX_SEND, 0xc0ffeeUL, 0);
  print("vm1: sent mailbox to host\n");
  print("vm1: exiting\n");
  hvc3(HVC_EXIT, 0, 0);

  for (;;) {
    asm volatile("wfe");
  }
}
