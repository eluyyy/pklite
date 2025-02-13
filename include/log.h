#ifndef PKLITE_LOG_H
#define PKLITE_LOG_H

#include "pklite.h"

#define LOG_DEBUG 0
#define LOG_INFO  1
#define LOG_WARN  2
#define LOG_ERR   3
#define LOG_PANIC 4

void log_init(void);
void log_set_level(int level);
int  log_level(void);
void log_write(int level, const char *tag, const char *msg);
void log_puts(const char *s);
void log_putx(u64 v);
void log_putd(u64 v);
void log_kv(const char *key, u64 value);

void panic(const char *msg) __attribute__((noreturn));

#endif
