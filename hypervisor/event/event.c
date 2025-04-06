#include "pklite.h"
#include "event.h"
#include "dev.h"
#include "log.h"

#define EVENT_CAP 256

static struct event g_events[EVENT_CAP];
static u64 g_seq;

void event_init(void)
{
  memset(g_events, 0, sizeof(g_events));
  g_seq = 0;
}

void event_emit(u64 type, u64 a, u64 b)
{
  struct event *ev = &g_events[g_seq % EVENT_CAP];
  ev->seq = g_seq;
  ev->type = type;
  ev->a = a;
  ev->b = b;
  g_seq++;
}

u64 event_count(void)
{
  return g_seq;
}

void event_dump(u64 max)
{
  u64 start = 0;
  u64 i;
  if (g_seq > EVENT_CAP) {
    start = g_seq - EVENT_CAP;
  }
  if (g_seq - start > max) {
    start = g_seq - max;
  }
  for (i = start; i < g_seq; i++) {
    struct event *ev = &g_events[i % EVENT_CAP];
    pl011_puts("event ");
    pl011_putd(ev->seq);
    pl011_puts(" type=");
    pl011_putd(ev->type);
    pl011_puts(" a=");
    pl011_putx(ev->a);
    pl011_puts(" b=");
    pl011_putx(ev->b);
    pl011_putc('\n');
  }
}

void trace_mark(const char *tag)
{
  event_emit(EV_TRACE, (u64)tag, 0);
}
