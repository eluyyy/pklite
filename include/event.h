#ifndef PKLITE_EVENT_H
#define PKLITE_EVENT_H

#include "pklite.h"

#define EV_BOOT     1
#define EV_HVC      2
#define EV_Fault    3
#define EV_VM       4
#define EV_POLICY   5
#define EV_SCHED    6
#define EV_TRACE    7

struct event {
  u64 seq;
  u64 type;
  u64 a;
  u64 b;
};

void event_init(void);
void event_emit(u64 type, u64 a, u64 b);
u64  event_count(void);
void event_dump(u64 max);
void trace_mark(const char *tag);

#endif
