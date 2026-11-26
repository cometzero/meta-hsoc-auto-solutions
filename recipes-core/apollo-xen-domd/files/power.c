/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include <sys/reboot.h>
#include <unistd.h>

/* Linux Xen's orderly shutdown worker invokes these as usermode helpers. */
int main(int argc, char **argv)
{
    const char *slash = strrchr(argv[0], '/');
    const char *name = slash ? slash + 1 : argv[0];
    int cmd;

    if (argc != 1 && !(argc == 2 && !strcmp(argv[1], "-f")))
        return 2;
    if (!strcmp(name, "poweroff"))
        cmd = RB_POWER_OFF;
    else if (!strcmp(name, "reboot"))
        cmd = RB_AUTOBOOT;
    else
        return 2;
    sync();
    if (reboot(cmd) < 0) {
        perror(name);
        return 1;
    }
    return 0;
}
