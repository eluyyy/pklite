#include "pklite.h"
#include "dev.h"
#include "log.h"
#include "event.h"

#define MMIO_MAX 16

struct mmio_region {
  u64 base;
  u64 size;
  const char *name;
  int used;
};

static struct mmio_region g_regions[MMIO_MAX];
static u64 g_traps;

static int ranges_overlap(u64 b0, u64 s0, u64 b1, u64 s1)
{
  if (s0 == 0 || s1 == 0) {
    return 0;
  }
  if (b0 <= b1) {
    return (b1 - b0) < s0;
  }
  return (b0 - b1) < s1;
}

void mmio_init(void)
{
  memset(g_regions, 0, sizeof(g_regions));
  g_traps = 0;
}

int mmio_register(u64 base, u64 size, const char *name)
{
  int i;
  if (size == 0) {
    return -1;
  }
  for (i = 0; i < MMIO_MAX; i++) {
    if (g_regions[i].used &&
        ranges_overlap(base, size, g_regions[i].base, g_regions[i].size)) {
      return -1;
    }
  }
  for (i = 0; i < MMIO_MAX; i++) {
    if (!g_regions[i].used) {
      g_regions[i].used = 1;
      g_regions[i].base = base;
      g_regions[i].size = size;
      g_regions[i].name = name;
      return 0;
    }
  }
  return -1;
}

int mmio_handle(u64 addr, u64 esr, u64 *value)
{
  int i;
  g_traps++;
  event_emit(EV_TRACE, addr, esr);
  for (i = 0; i < MMIO_MAX; i++) {
    if (g_regions[i].used && addr >= g_regions[i].base &&
        (addr - g_regions[i].base) < g_regions[i].size) {
      if (value != (u64 *)0) {
        *value = 0;
      }
      return 1;
    }
  }
  return 0;
}

u64 mmio_traps(void)
{
  return g_traps;
}
