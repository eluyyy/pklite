#include "pklite.h"
#include "log.h"
#include "dev.h"

static int g_level = LOG_INFO;

void log_init(void)
{
  pl011_init();
  g_level = LOG_INFO;
}

void log_set_level(int level) { g_level = level; }
int  log_level(void) { return g_level; }

static const char *level_tag(int level)
{
  switch (level) {
  case LOG_DEBUG: return "debug";
  case LOG_INFO:  return "info";
  case LOG_WARN:  return "warn";
  case LOG_ERR:   return "error";
  case LOG_PANIC: return "panic";
  default:        return "?";
  }
}

void log_write(int level, const char *tag, const char *msg)
{
  if (level < g_level) {
    return;
  }
  pl011_puts("[");
  pl011_puts(level_tag(level));
  pl011_puts("] ");
  pl011_puts(tag);
  pl011_puts(": ");
  pl011_puts(msg);
  pl011_putc('\n');
}

void log_puts(const char *s) { pl011_puts(s); }
void log_putx(u64 v) { pl011_putx(v); }
void log_putd(u64 v) { pl011_putd(v); }

void log_kv(const char *key, u64 value)
{
  pl011_puts("  ");
  pl011_puts(key);
  pl011_puts(" = ");
  pl011_putx(value);
  pl011_putc('\n');
}

void panic(const char *msg)
{
  pl011_puts("\npklite panic: ");
  pl011_puts(msg);
  pl011_putc('\n');
  for (;;) {
    asm volatile("wfe");
  }
}
