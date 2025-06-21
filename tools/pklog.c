#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 1024

static int g_faults;
static int g_denied;
static int g_vms;
static int g_mbox;
static int g_boot;

static int contains(const char *hay, const char *needle)
{
    return strstr(hay, needle) != NULL;
}

static void feed(const char *line)
{
    if (contains(line, "pklite hypervisor")) {
        g_boot++;
    }
    if (contains(line, "stage2 fault")) {
        g_faults++;
        if (contains(line, "denied")) {
            g_denied++;
        }
    }
    if (contains(line, "protected vm running")) {
        g_vms++;
    }
    if (contains(line, "mailbox from vm = 0x0000000000c0ffee")) {
        g_mbox++;
    }
}

static int check(const char *name, int value, int want)
{
    printf("%-24s %s (%d)\n", name, value == want ? "ok" : "FAIL", value);
    return value == want ? 0 : 1;
}

int main(int argc, char **argv)
{
    char line[MAX_LINE];
    FILE *f = stdin;
    int rc = 0;

    if (argc > 1) {
        f = fopen(argv[1], "r");
        if (f == NULL) {
            fprintf(stderr, "pklog: cannot open %s\n", argv[1]);
            return 2;
        }
    }

    while (fgets(line, sizeof(line), f) != NULL) {
        feed(line);
    }
    if (f != stdin) {
        fclose(f);
    }

    printf("pklite log report\n");
    rc |= check("boot banner", g_boot, 1);
    rc |= check("stage2 faults", g_faults, 2);
    rc |= check("denied accesses", g_denied, 2);
    rc |= check("protected vm run", g_vms, 1);
    rc |= check("mailbox delivered", g_mbox, 1);
    printf("result: %s\n", rc == 0 ? "pass" : "fail");
    return rc;
}
