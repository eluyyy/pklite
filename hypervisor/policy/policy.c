#include "pklite.h"
#include "policy.h"
#include "log.h"
#include "event.h"

#define POLICY_SLOTS 4096

struct policy_entry {
  u64 page;
  u64 owner;
  u64 perms;
  int used;
};

static struct policy_entry g_policy[POLICY_SLOTS];
static u64 g_denials;

void policy_init(void)
{
  memset(g_policy, 0, sizeof(g_policy));
  g_denials = 0;
}

static struct policy_entry *find(u64 page)
{
  u64 i;
  for (i = 0; i < POLICY_SLOTS; i++) {
    if (g_policy[i].used && g_policy[i].page == page) {
      return &g_policy[i];
    }
  }
  return (struct policy_entry *)0;
}

int policy_claim(u64 page, u64 owner, u64 perms)
{
  struct policy_entry *e = find(page);
  u64 i;
  if (e != (struct policy_entry *)0) {
    e->owner = owner;
    e->perms = perms;
    return 0;
  }
  for (i = 0; i < POLICY_SLOTS; i++) {
    if (!g_policy[i].used) {
      g_policy[i].used = 1;
      g_policy[i].page = page;
      g_policy[i].owner = owner;
      g_policy[i].perms = perms;
      return 0;
    }
  }
  return -1;
}

int policy_release(u64 page, u64 owner)
{
  struct policy_entry *e = find(page);
  if (e == (struct policy_entry *)0) {
    return -1;
  }
  if (e->owner != owner) {
    return -1;
  }
  e->used = 0;
  return 0;
}

int policy_check(u64 page, u64 owner, u64 perms)
{
  struct policy_entry *e = find(page);
  if (e == (struct policy_entry *)0) {
    return 1;
  }
  if (e->owner != owner) {
    return 0;
  }
  return (e->perms & perms) == perms;
}

u64 policy_owner(u64 page)
{
  struct policy_entry *e = find(page);
  return (e == (struct policy_entry *)0) ? OWNER_HYP : e->owner;
}

void policy_audit(u64 page, u64 owner, u64 perms, int allowed)
{
  if (!allowed) {
    g_denials++;
  }
  event_emit(EV_POLICY, page, (allowed << 16) | (owner << 8) | perms);
}

u64 policy_denials(void)
{
  return g_denials;
}
