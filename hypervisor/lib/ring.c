#include "pklite.h"
#include "ring.h"

void ring_init(struct ring *r, u8 *data, u64 capacity)
{
  r->data = data;
  r->capacity = capacity;
  r->head = 0;
  r->tail = 0;
  r->count = 0;
  r->dropped = 0;
}

int ring_push(struct ring *r, const u8 *src, u64 len)
{
  u64 i;
  if (len > r->capacity - r->count) {
    r->dropped++;
    return -1;
  }
  for (i = 0; i < len; i++) {
    r->data[r->head] = src[i];
    r->head = (r->head + 1) % r->capacity;
  }
  r->count += len;
  return 0;
}

u64 ring_pop(struct ring *r, u8 *dst, u64 len)
{
  u64 i;
  if (len > r->count) {
    len = r->count;
  }
  for (i = 0; i < len; i++) {
    dst[i] = r->data[r->tail];
    r->tail = (r->tail + 1) % r->capacity;
  }
  r->count -= len;
  return len;
}

u64 ring_count(const struct ring *r) { return r->count; }
u64 ring_dropped(const struct ring *r) { return r->dropped; }
