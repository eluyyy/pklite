#ifndef PKLITE_RING_H
#define PKLITE_RING_H

#include "pklite.h"

struct ring {
  u8  *data;
  u64  capacity;
  u64  head;
  u64  tail;
  u64  count;
  u64  dropped;
};

void ring_init(struct ring *r, u8 *data, u64 capacity);
int  ring_push(struct ring *r, const u8 *src, u64 len);
u64  ring_pop(struct ring *r, u8 *dst, u64 len);
u64  ring_count(const struct ring *r);
u64  ring_dropped(const struct ring *r);

#endif
