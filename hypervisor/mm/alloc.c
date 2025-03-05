#include "pklite.h"
#include "mm.h"
#include "log.h"

#define BITMAP_WORDS ((PMM_PAGES + 63) / 64)

static u64 g_bitmap[BITMAP_WORDS];
static u64 g_free;
static u64 g_total;

#define KPOOL_PAGES 4096
static u8  g_kpool[KPOOL_PAGES * PAGE_SIZE] __attribute__((aligned(PAGE_SIZE)));
static u64 g_kpool_used;

u64 kalloc_page(void)
{
  u64 p;
  if (g_kpool_used + PAGE_SIZE > sizeof(g_kpool)) {
    panic("kernel pool exhausted");
  }
  p = (u64)&g_kpool[g_kpool_used];
  g_kpool_used += PAGE_SIZE;
  memset((void *)p, 0, PAGE_SIZE);
  return p;
}

u64 kalloc_pages(u64 count)
{
  u64 base;
  if (g_kpool_used + count * PAGE_SIZE > sizeof(g_kpool)) {
    panic("kernel pool exhausted");
  }
  base = (u64)&g_kpool[g_kpool_used];
  g_kpool_used += count * PAGE_SIZE;
  memset((void *)base, 0, count * PAGE_SIZE);
  return base;
}

void pmm_init(void)
{
  memset(g_bitmap, 0, sizeof(g_bitmap));
  g_free = PMM_PAGES;
  g_total = PMM_PAGES;
}

static int bit_test(u64 i) { return (g_bitmap[i >> 6] >> (i & 63)) & 1; }
static void bit_set(u64 i) { g_bitmap[i >> 6] |= (1UL << (i & 63)); }
static void bit_clear(u64 i) { g_bitmap[i >> 6] &= ~(1UL << (i & 63)); }

u64 pmm_alloc(void)
{
  u64 i;
  for (i = 0; i < PMM_PAGES; i++) {
    if (!bit_test(i)) {
      bit_set(i);
      g_free--;
      return PMM_BASE + i * PAGE_SIZE;
    }
  }
  return 0;
}

u64 pmm_alloc_pages(u64 count)
{
  u64 run = 0;
  u64 start = 0;
  u64 i;
  for (i = 0; i < PMM_PAGES; i++) {
    if (!bit_test(i)) {
      if (run == 0) {
        start = i;
      }
      run++;
      if (run == count) {
        u64 j;
        for (j = 0; j < count; j++) {
          bit_set(start + j);
        }
        g_free -= count;
        return PMM_BASE + start * PAGE_SIZE;
      }
    } else {
      run = 0;
    }
  }
  return 0;
}

void pmm_free(u64 page)
{
  u64 i;
  if (page < PMM_BASE || page >= PMM_BASE + PMM_SIZE) {
    return;
  }
  i = (page - PMM_BASE) / PAGE_SIZE;
  if (bit_test(i)) {
    bit_clear(i);
    g_free++;
  }
}

u64 pmm_free_pages(void)  { return g_free; }
u64 pmm_used_pages(void)  { return g_total - g_free; }
u64 pmm_total_pages(void) { return g_total; }
