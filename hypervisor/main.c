#include "pklite.h"
#include "hvc.h"
#include "log.h"
#include "mm.h"
#include "vm.h"
#include "event.h"
#include "policy.h"
#include "dev.h"
#include "irq.h"

void enter_el1(u64 pc, u64 sp, u64 vttbr, u64 ttbr0, u64 tcr, u64 mair);
void host_entry(void);

u64 g_el1_l1[512] __attribute__((aligned(PAGE_SIZE)));
u64 g_secret_pa;
u64 g_mbox_pa;
u64 g_pvm_stack_pa;

static void build_el1_identity(void)
{
  u64 i;
  for (i = 0; i < 4; i++) {
    g_el1_l1[i] = (i * 0x40000000UL) | 0x1UL | (1UL << 10) | (3UL << 8);
  }
}

static void banner(void)
{
  pl011_puts("\npklite hypervisor\n");
  pl011_puts("  version ");
  pl011_putd(PKLITE_VERSION_MAJOR);
  pl011_putc('.');
  pl011_putd(PKLITE_VERSION_MINOR);
  pl011_puts("  protected vm monitor for arm64 el2\n");
}

void hv_main(void)
{
  struct vm *host;
  u64 vtcr;
  u64 hcr;
  u64 tcr;
  u64 mair;

  log_init();
  banner();

  pmm_init();
  policy_init();
  event_init();
  mmio_init();
  irq_init();
  vm_subsystem_init();
  event_emit(EV_BOOT, PKLITE_VERSION, 0);

  host = vm_get(0);
  s2_map_range(&host->s2, (u64)__image_start, (u64)__image_start,
               (u64)__rodata_end - (u64)__image_start, S2_AP_RO);
  s2_map_range(&host->s2, (u64)__data_start, (u64)__data_start,
               (u64)__data_end - (u64)__data_start, S2_AP_RW);
  s2_map_range(&host->s2, (u64)__bss_start, (u64)__bss_start,
               (u64)__bss_end - (u64)__bss_start, S2_AP_RW);
  s2_map_range(&host->s2, (u64)__stack_bottom, (u64)__stack_bottom,
               (u64)__stack_top - (u64)__stack_bottom, S2_AP_RW);

  g_secret_pa = pmm_alloc();
  g_mbox_pa = pmm_alloc();
  g_pvm_stack_pa = pmm_alloc();
  s2_map_page(&host->s2, g_secret_pa, g_secret_pa, S2_AP_RW);
  s2_map_page(&host->s2, g_mbox_pa, g_mbox_pa, S2_AP_RW);
  s2_map_page(&host->s2, g_pvm_stack_pa, g_pvm_stack_pa, S2_AP_RW);
  memset((void *)g_secret_pa, 0, PAGE_SIZE);
  memset((void *)g_mbox_pa, 0, PAGE_SIZE);

  build_el1_identity();

  vtcr = 25UL | (1UL << 6) | (1UL << 8) | (1UL << 10) | (3UL << 12) | (2UL << 16);
  hcr = (1UL << 31) | (1UL << 0);
  tcr = 25UL | (1UL << 8) | (1UL << 10) | (3UL << 12) | (2UL << 32);
  mair = 0xffUL;

  asm volatile("msr vtcr_el2, %0" ::"r"(vtcr));
  asm volatile("msr hcr_el2, %0" ::"r"(hcr));

  log_kv("pmm_free", pmm_free_pages());
  log_kv("pmm_total", pmm_total_pages());
  log_kv("secret_pa", g_secret_pa);
  log_kv("mbox_pa", g_mbox_pa);
  log_kv("pvm_stack_pa", g_pvm_stack_pa);

  pl011_puts("pklite: entering host at el1\n");

  enter_el1((u64)host_entry,
            (u64)__stack_top - 0x4000,
            s2_root(&host->s2) | (0UL << 48),
            (u64)g_el1_l1,
            tcr,
            mair);

  for (;;) {
  }
}
