#include "pklite.h"
#include "hvc.h"

extern u64 g_secret_pa;
extern u64 g_mbox_pa;
extern u64 g_pvm_stack_pa;
void guest_main(void);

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

void host_main(void)
{
  u64 value;

  print("host: entered el1 under stage2\n");
  print("host: hvc version ");
  printx(hvc3(HVC_VERSION, 0, 0));
  print("\n");

  *(volatile u64 *)g_secret_pa = 0xfeedfaceUL;
  value = *(volatile u64 *)g_secret_pa;
  print("host: secret before protect = ");
  printx(value);
  print("\n");

  hvc3(HVC_PROTECT, g_secret_pa, 0);
  print("host: requested protection of secret page\n");

  value = *(volatile u64 *)g_secret_pa;
  print("host: secret after protect = ");
  printx(value);
  print(" (denied path)\n");

  hvc3(HVC_VM_CREATE, (u64)guest_main, g_pvm_stack_pa);
  print("host: created protected vm 1\n");
  hvc3(HVC_VM_RUN, 0, 0);
  print("host: protected vm returned\n");

  value = hvc3(HVC_MBOX_RECV, 0, 0);
  print("host: mailbox from vm = ");
  printx(value);
  print("\n");

  print("host: free pages ");
  printx(hvc3(HVC_STATS, 0, 0));
  print(" events ");
  printx(hvc3(HVC_STATS, 1, 0));
  print(" denials ");
  printx(hvc3(HVC_STATS, 2, 0));
  print("\n");

  print("host: done\n");
  hvc3(HVC_EXIT, 0, 0);

  for (;;) {
    asm volatile("wfe");
  }
}
