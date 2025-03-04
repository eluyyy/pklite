#include <stdio.h>
#include <string.h>
#include "ring.h"
#include "list.h"

static int g_fail;

static void check(const char *name, int cond)
{
    printf("%-28s %s\n", name, cond ? "ok" : "FAIL");
    if (!cond) {
        g_fail = 1;
    }
}

struct node {
    struct list_head link;
    int value;
};

int main(void)
{
    unsigned char buf[8];
    struct ring r;
    unsigned char out[8];
    struct list_head head;
    struct node a;
    struct node b;
    struct node c;

    ring_init(&r, buf, sizeof(buf));
    check("ring init empty", ring_count(&r) == 0);

    check("ring push 4", ring_push(&r, (const unsigned char *)"abcd", 4) == 0);
    check("ring count 4", ring_count(&r) == 4);
    check("ring push 4 more", ring_push(&r, (const unsigned char *)"efgh", 4) == 0);
    check("ring full", ring_count(&r) == 8);
    check("ring overflow drops", ring_push(&r, (const unsigned char *)"i", 1) == -1);
    check("ring dropped 1", ring_dropped(&r) == 1);

    check("ring pop 4", ring_pop(&r, out, 4) == 4);
    check("ring fifo order", memcmp(out, "abcd", 4) == 0);
    check("ring count 4", ring_count(&r) == 4);
    check("ring wrap push", ring_push(&r, (const unsigned char *)"ijkl", 4) == 0);
    check("ring pop 8", ring_pop(&r, out, 8) == 8);
    check("ring wrapped order", memcmp(out, "efghijkl", 8) == 0);

    list_init(&head);
    check("list empty", list_empty(&head) == 1);
    a.value = 1;
    b.value = 2;
    c.value = 3;
    list_add_tail(&head, &a.link);
    list_add_tail(&head, &b.link);
    list_add_tail(&head, &c.link);
    check("list not empty", list_empty(&head) == 0);
    check("list entry a", list_entry(head.next, struct node, link)->value == 1);
    list_del(&b.link);
    check("list del middle", c.link.prev == &a.link && a.link.next == &c.link);
    check("list head next", list_entry(head.next, struct node, link)->value == 1);

    printf("result: %s\n", g_fail ? "fail" : "pass");
    return g_fail;
}
