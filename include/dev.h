#ifndef PKLITE_DEV_H
#define PKLITE_DEV_H

#include "pklite.h"

void pl011_init(void);
void pl011_putc(char c);
void pl011_puts(const char *s);
void pl011_putx(u64 v);
void pl011_putd(u64 v);

void mmio_init(void);
int  mmio_register(u64 base, u64 size, const char *name);
int  mmio_handle(u64 addr, u64 esr, u64 *value);
u64  mmio_traps(void);

#endif
