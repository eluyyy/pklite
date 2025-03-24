#include "pklite.h"
#include "mm.h"
#include "policy.h"

#define S2_AF     (1UL << 10)
#define S2_SH_IS  (3UL << 8)
#define S2_MEM_NORMAL (0xFUL << 2)
#define S2_S2AP(ap) (((u64)(ap) & 0x3UL) << 6)
#define S2_S2AP_MASK (0x3UL << 6)
#define S2_ADDR_MASK 0x0000FFFFFFFFF000UL
#define S2_PAGE_ATTR(ap) (DESC_VALID | DESC_PAGE | S2_MEM_NORMAL | S2_AF | S2_SH_IS | S2_S2AP(ap))

static u64 *table_new(void)
{
  return (u64 *)kalloc_page();
}

static u64 *walk_l3(struct s2_ctx *ctx, u64 ipa, int create)
{
  u64 *l1 = (u64 *)ctx->l1;
  u64 *l2;
  u64 *l3;
  u64 i1 = (ipa >> 30) & 0x1ffUL;
  u64 i2 = (ipa >> 21) & 0x1ffUL;
  u64 i3 = (ipa >> 12) & 0x1ffUL;

  if ((l1[i1] & DESC_VALID) == 0) {
    if (!create) {
      return (u64 *)0;
    }
    l1[i1] = (u64)table_new() | DESC_VALID | DESC_TABLE;
  }
  l2 = (u64 *)(l1[i1] & PAGE_MASK);

  if ((l2[i2] & DESC_VALID) == 0) {
    if (!create) {
      return (u64 *)0;
    }
    l2[i2] = (u64)table_new() | DESC_VALID | DESC_TABLE;
  }
  l3 = (u64 *)(l2[i2] & PAGE_MASK);

  return &l3[i3];
}

void s2_init(struct s2_ctx *ctx, u64 vmid)
{
  ctx->l1 = kalloc_page();
  ctx->mapped = 0;
  ctx->vmid = vmid;
}

void s2_map_page(struct s2_ctx *ctx, u64 ipa, u64 pa, u64 ap)
{
  u64 *entry = walk_l3(ctx, ipa, 1);
  int was_valid = (*entry & DESC_VALID) != 0;
  *entry = (pa & S2_ADDR_MASK) | S2_PAGE_ATTR(ap);
  if (!was_valid) {
    ctx->mapped++;
  }
}

void s2_map_range(struct s2_ctx *ctx, u64 ipa, u64 pa, u64 size, u64 ap)
{
  u64 off;
  for (off = 0; off < size; off += PAGE_SIZE) {
    s2_map_page(ctx, ipa + off, pa + off, ap);
  }
}

void s2_unmap_page(struct s2_ctx *ctx, u64 ipa)
{
  u64 *entry = walk_l3(ctx, ipa, 0);
  if (entry != (u64 *)0 && (*entry & DESC_VALID) != 0) {
    *entry = 0;
    if (ctx->mapped > 0) {
      ctx->mapped--;
    }
  }
}

void s2_unmap_range(struct s2_ctx *ctx, u64 ipa, u64 size)
{
  u64 off;
  for (off = 0; off < size; off += PAGE_SIZE) {
    s2_unmap_page(ctx, ipa + off);
  }
}

void s2_protect_page(struct s2_ctx *ctx, u64 ipa, u64 ap)
{
  u64 *entry = walk_l3(ctx, ipa, 0);
  if (entry != (u64 *)0 && (*entry & DESC_VALID) != 0) {
    *entry = (*entry & ~S2_S2AP_MASK) | S2_S2AP(ap);
  }
}

u64 s2_lookup(struct s2_ctx *ctx, u64 ipa)
{
  u64 *entry = walk_l3(ctx, ipa, 0);
  return (entry == (u64 *)0) ? 0 : *entry;
}

int s2_is_mapped(struct s2_ctx *ctx, u64 ipa, u64 perms)
{
  u64 e = s2_lookup(ctx, ipa);
  u64 ap;
  u64 need = 0;

  if ((e & DESC_VALID) == 0 || (e & DESC_PAGE) == 0) {
    return 0;
  }
  ap = (e >> 6) & 0x3UL;
  if ((perms & PERM_R) != 0) {
    need |= 0x1UL;
  }
  if ((perms & PERM_W) != 0) {
    need |= 0x2UL;
  }
  return (ap & need) == need;
}

u64 s2_root(struct s2_ctx *ctx)
{
  return ctx->l1;
}

void s2_flush(void)
{
  asm volatile("dsb ishst");
  asm volatile("tlbi vmalls12e1is");
  asm volatile("dsb ish");
  asm volatile("isb");
}

void s2_flush_vmid(u64 vmid)
{
  (void)vmid;
  asm volatile("dsb ishst");
  asm volatile("tlbi vmalls12e1is");
  asm volatile("dsb ish");
  asm volatile("isb");
}
