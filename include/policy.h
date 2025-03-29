#ifndef PKLITE_POLICY_H
#define PKLITE_POLICY_H

#include "pklite.h"

#define OWNER_HYP  0
#define OWNER_HOST 1
#define OWNER_VM   2

#define PERM_R 0x1
#define PERM_W 0x2
#define PERM_X 0x4

void policy_init(void);
int  policy_claim(u64 page, u64 owner, u64 perms);
int  policy_release(u64 page, u64 owner);
int  policy_check(u64 page, u64 owner, u64 perms);
u64  policy_owner(u64 page);
void policy_audit(u64 page, u64 owner, u64 perms, int allowed);
u64  policy_denials(void);

#endif
