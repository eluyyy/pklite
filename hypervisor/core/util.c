#include "pklite.h"

void *memset(void *d, int c, u64 n)
{
  u8 *p = (u8 *)d;
  while (n-- > 0) {
    *p++ = (u8)c;
  }
  return d;
}

void *memcpy(void *d, const void *s, u64 n)
{
  u8 *dp = (u8 *)d;
  const u8 *sp = (const u8 *)s;
  while (n-- > 0) {
    *dp++ = *sp++;
  }
  return d;
}

u64 strlen(const char *s)
{
  u64 n = 0;
  while (s[n] != '\0') {
    n++;
  }
  return n;
}

int strcmp(const char *a, const char *b)
{
  while (*a != '\0' && *a == *b) {
    a++;
    b++;
  }
  return (int)(u8)*a - (int)(u8)*b;
}
