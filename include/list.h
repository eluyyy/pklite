#ifndef PKLITE_LIST_H
#define PKLITE_LIST_H

#include "pklite.h"

struct list_head {
  struct list_head *next;
  struct list_head *prev;
};

static inline void list_init(struct list_head *head)
{
  head->next = head;
  head->prev = head;
}

static inline void list_add(struct list_head *head, struct list_head *node)
{
  node->next = head->next;
  node->prev = head;
  head->next->prev = node;
  head->next = node;
}

static inline void list_add_tail(struct list_head *head, struct list_head *node)
{
  node->next = head;
  node->prev = head->prev;
  head->prev->next = node;
  head->prev = node;
}

static inline void list_del(struct list_head *node)
{
  node->prev->next = node->next;
  node->next->prev = node->prev;
  node->next = node;
  node->prev = node;
}

static inline int list_empty(const struct list_head *head)
{
  return head->next == head;
}

#define list_entry(ptr, type, member) \
  ((type *)((char *)(ptr) - (u64)&((type *)0)->member))

#define list_for_each(pos, head) \
  for (pos = (head)->next; pos != (head); pos = pos->next)

#endif
