#ifndef PKLITE_IRQ_H
#define PKLITE_IRQ_H

#include "pklite.h"

#define GICD_BASE 0x08000000UL
#define GICR_BASE 0x080A0000UL

void irq_init(void);
void irq_enable(void);
void irq_disable(void);
void timer_init(u64 interval);
void timer_start(void);
void timer_stop(void);
u64  timer_ticks(void);
void gic_init(void);
void gic_enable_spi(u64 irq);
void gic_ack_eoi(void);

#endif
