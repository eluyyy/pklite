#ifndef PKLITE_HVC_H
#define PKLITE_HVC_H

#include "pklite.h"

#define PKLITE_HVC_MAGIC 0x504b4c54UL

#define HVC_VERSION   0x80000000UL
#define HVC_PUTC      0x80000001UL
#define HVC_PUTS      0x80000002UL
#define HVC_PUTX      0x80000003UL
#define HVC_DONATE    0x80000004UL
#define HVC_PROTECT   0x80000005UL
#define HVC_RELEASE   0x80000006UL
#define HVC_VM_CREATE 0x80000007UL
#define HVC_VM_RUN    0x80000008UL
#define HVC_MBOX_SEND 0x80000009UL
#define HVC_MBOX_RECV 0x8000000AUL
#define HVC_YIELD     0x8000000BUL
#define HVC_EXIT      0x8000000CUL
#define HVC_STATS     0x8000000DUL
#define HVC_OWNER     0x8000000EUL
#define HVC_TRACE     0x8000000FUL

#define HVC_FLAG_HOST_ONLY 0x1UL

#define HVC_ERR_BADID     ((u64)-1)
#define HVC_ERR_BADARG    ((u64)-2)
#define HVC_ERR_NOMEM     ((u64)-3)
#define HVC_ERR_DENIED    ((u64)-4)
#define HVC_ERR_STATE     ((u64)-5)

#define PKLITE_VERSION_MAJOR 0
#define PKLITE_VERSION_MINOR 9
#define PKLITE_VERSION ((PKLITE_VERSION_MAJOR << 16) | PKLITE_VERSION_MINOR)

struct exc_frame;
void hvc_dispatch(struct exc_frame *frame);
int  hvc_is_host_only(u64 id);

struct exc_frame {
  u64 x[31];
  u64 sp_el0;
  u64 sp_el1;
  u64 elr;
  u64 spsr;
  u64 esr;
  u64 far;
};

#endif
