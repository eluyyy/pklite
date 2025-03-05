#ifndef PKLITE_MM_H
#define PKLITE_MM_H

#include "pklite.h"

#define DESC_VALID 0x1UL
#define DESC_TABLE 0x2UL
#define DESC_PAGE  0x2UL
#define S2_AP_NONE 0x0UL
#define S2_AP_RW   0x3UL
#define S2_AP_RO   0x1UL

struct s2_ctx {
  u64 l1;
  u64 mapped;
  u64 vmid;
};

void pmm_init(void);
u64  pmm_alloc(void);
u64  pmm_alloc_pages(u64 count);
void pmm_free(u64 page);
u64  pmm_free_pages(void);
u64  pmm_used_pages(void);
u64  pmm_total_pages(void);

void s2_init(struct s2_ctx *ctx, u64 vmid);
void s2_map_page(struct s2_ctx *ctx, u64 ipa, u64 pa, u64 ap);
void s2_map_range(struct s2_ctx *ctx, u64 ipa, u64 pa, u64 size, u64 ap);
void s2_unmap_page(struct s2_ctx *ctx, u64 ipa);
void s2_unmap_range(struct s2_ctx *ctx, u64 ipa, u64 size);
void s2_protect_page(struct s2_ctx *ctx, u64 ipa, u64 ap);
int  s2_is_mapped(struct s2_ctx *ctx, u64 ipa, u64 perms);
u64  s2_lookup(struct s2_ctx *ctx, u64 ipa);
u64  s2_root(struct s2_ctx *ctx);
void s2_flush(void);
void s2_flush_vmid(u64 vmid);

u64  kalloc_page(void);
u64  kalloc_pages(u64 count);

#endif
