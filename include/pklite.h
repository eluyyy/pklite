#ifndef PKLITE_H
#define PKLITE_H

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long      u64;
typedef signed long        s64;
typedef unsigned long      usize;

#define NULL ((void *)0)

#define PAGE_SHIFT 12
#define PAGE_SIZE  (1UL << PAGE_SHIFT)
#define PAGE_MASK  (~(PAGE_SIZE - 1))
#define PAGE_ALIGN(x) (((x) + PAGE_SIZE - 1) & PAGE_MASK)
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

#define UART_BASE 0x09000000UL

extern char __image_start[];
extern char __rodata_end[];
extern char __data_start[];
extern char __data_end[];
extern char __image_end[];
extern char __bss_start[];
extern char __bss_end[];
extern char __stack_bottom[];
extern char __stack_top[];

#define RAM_BASE   0x40000000UL
#define RAM_SIZE   0x10000000UL

#define PMM_BASE   0x48000000UL
#define PMM_PAGES  32768UL
#define PMM_SIZE   (PMM_PAGES * PAGE_SIZE)

#define MAX_VMS    8
#define MAX_VCPUS  16

#define VCPU_NONE  0
#define VCPU_READY 1
#define VCPU_RUN   2
#define VCPU_OFF   3

void *memset(void *d, int c, u64 n);
void *memcpy(void *d, const void *s, u64 n);
u64   strlen(const char *s);
int   strcmp(const char *a, const char *b);

#endif
