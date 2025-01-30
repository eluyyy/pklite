#include "pklite.h"
#include "dev.h"

static inline void wr32(u64 a, u32 v) { *(volatile u32 *)a = v; }
static inline u32 rd32(u64 a) { return *(volatile u32 *)a; }

void pl011_init(void)
{
  wr32(UART_BASE + 0x30, 0x0);
  wr32(UART_BASE + 0x44, 0x7);
  wr32(UART_BASE + 0x38, 0x0);
  wr32(UART_BASE + 0x2c, 0x70);
  wr32(UART_BASE + 0x24, 1);
  wr32(UART_BASE + 0x28, 0);
  wr32(UART_BASE + 0x30, 0x301);
}

static void tx(void)
{
  while (rd32(UART_BASE + 0x18) & (1u << 5)) {
  }
}

void pl011_putc(char c)
{
  if (c == '\n') {
    tx();
    *(volatile u8 *)(UART_BASE) = '\r';
  }
  tx();
  *(volatile u8 *)(UART_BASE) = (u8)c;
}

void pl011_puts(const char *s)
{
  while (*s != '\0') {
    pl011_putc(*s++);
  }
}

void pl011_putx(u64 v)
{
  static const char h[] = "0123456789abcdef";
  int i;
  pl011_puts("0x");
  for (i = 60; i >= 0; i -= 4) {
    pl011_putc(h[(v >> i) & 0xf]);
  }
}

void pl011_putd(u64 v)
{
  char b[21];
  int i = 0;
  if (v == 0) {
    pl011_putc('0');
    return;
  }
  while (v > 0) {
    b[i++] = (char)('0' + (v % 10));
    v /= 10;
  }
  while (i > 0) {
    pl011_putc(b[--i]);
  }
}
