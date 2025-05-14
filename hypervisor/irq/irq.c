#include "pklite.h"
#include "irq.h"
#include "log.h"
#include "event.h"

static u64 g_ticks;
static u64 g_interval = 1000000;

static inline void wr32(u64 a, u32 v) { *(volatile u32 *)a = v; }
static inline void wr8(u64 a, u8 v) { *(volatile u8 *)a = v; }
static inline u32 rd32(u64 a) { return *(volatile u32 *)a; }
static inline u64 rd64_cnt(void)
{
  u64 v;
  asm volatile("mrs %0, cntpct_el0" : "=r"(v));
  return v;
}

void irq_init(void)
{
  g_ticks = 0;
}

void irq_enable(void)
{
  asm volatile("msr daifclr, #2");
}

void irq_disable(void)
{
  asm volatile("msr daifset, #2");
}

void timer_init(u64 interval)
{
  g_interval = interval;
  asm volatile("msr cnthctl_el2, %0" ::"r"(0UL));
  asm volatile("isb");
  asm volatile("msr cnthp_ctl_el2, %0" ::"r"(0UL));
  asm volatile("msr cnthp_tval_el2, %0" ::"r"(interval));
  asm volatile("isb");
}

void timer_start(void)
{
  asm volatile("msr cnthp_tval_el2, %0" ::"r"(g_interval));
  asm volatile("msr cnthp_ctl_el2, %0" ::"r"(1UL));
  asm volatile("isb");
}

void timer_stop(void)
{
  asm volatile("msr cnthp_ctl_el2, %0" ::"r"(0UL));
  asm volatile("isb");
}

u64 timer_ticks(void)
{
  return g_ticks;
}

void gic_init(void)
{
  u64 base = GICD_BASE;
  u64 rbase = GICR_BASE;
  u32 typer;
  u32 lines;
  u32 i;
  asm volatile("msr icc_sre_el2, %0" ::"r"(1UL));
  asm volatile("isb");
  asm volatile("msr icc_igrpen1_el1, %0" ::"r"(1UL));
  asm volatile("isb");
  wr32(base + 0x000, (1u << 5) | (1u << 0));
  asm volatile("isb");
  typer = rd32(base + 0x004);
  lines = (typer & 0x1fu) + 1u;
  if (lines > 32u) {
    lines = 32u;
  }
  for (i = 1; i < lines; i++) {
    wr32(base + 0x080 + i * 4u, 0xffffffffu);
  }
  for (i = 32u; i < lines * 32u; i += 4u) {
    wr32(base + 0x400 + i, 0xa0a0a0a0u);
  }
  wr32(rbase + 0x0080, 0xffffffffu);
  wr32(rbase + 0x0100, 0xffffffffu);
  asm volatile("isb");
}

void gic_enable_spi(u64 irq)
{
  u64 base = GICD_BASE;
  u32 bit;
  if (irq < 32) {
    return;
  }
  bit = 1u << (irq % 32);
  wr32(base + 0x080 + (irq / 32) * 4, bit);
  wr8(base + 0x400 + irq, 0xa0);
  wr32(base + 0x280 + (irq / 32) * 4, bit);
  wr32(base + 0x100 + (irq / 32) * 4, bit);
}

void gic_ack_eoi(void)
{
}

u64 irq_counter(void)
{
  return g_ticks;
}

void irq_tick(void)
{
  g_ticks++;
  event_emit(EV_SCHED, g_ticks, rd64_cnt());
}
