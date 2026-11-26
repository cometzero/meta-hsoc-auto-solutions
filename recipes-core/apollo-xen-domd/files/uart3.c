// SPDX-License-Identifier: MIT
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <inttypes.h>
#include <linux/serial.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

/* glibc omits this Linux asm-generic/termios.h modem-control bit. */
#ifndef TIOCM_LOOP
#define TIOCM_LOOP 0x8000
#endif

/* Linux serial-core may insert serial-base children between the tty and its DT node. */
static bool assigned_uart(const char *tty)
{
    char *device = NULL;
    if (asprintf(&device, "%s/device", tty) < 0)
        return false;
    char *parent = realpath(device, NULL);
    free(device);
    if (!parent)
        return false;
    bool found = false;
    for (char *last; (last = strrchr(parent, '/')) && last != parent; *last = '\0') {
        char *link = NULL;
        if (asprintf(&link, "%s/of_node", parent) < 0)
            break;
        char *node = realpath(link, NULL);
        free(link);
        if (node) {
            const char *name = strrchr(node, '/');
            found = name && (!strcmp(name, "/serial@34010000") ||
                             !strcmp(name, "/uart@34010000"));
            free(node);
            if (found)
                break;
        }
    }
    free(parent);
    return found;
}

static long long irq_count(unsigned int irq)
{
    FILE *fp = fopen("/proc/interrupts", "r");
    if (!fp)
        return -1;
    char *line = NULL;
    size_t size = 0;
    long long total = -1;
    while (getline(&line, &size, fp) > 0) {
        char *end, *p = line;
        unsigned long number = strtoul(p, &end, 10);
        if (end == p || *end != ':' || number != irq)
            continue;
        p = end + 1;
        total = 0;
        for (;;) {
            unsigned long count = strtoul(p, &end, 10);
            if (p == end)
                break;
            total += count;
            p = end;
        }
        break;
    }
    free(line);
    fclose(fp);
    return total;
}

static int probe(const char *tty)
{
    char path[64];
    snprintf(path, sizeof(path), "/dev/%s", tty);
    int fd = open(path, O_RDWR | O_CLOEXEC | O_NOCTTY | O_NONBLOCK);
    if (fd < 0)
        return -1;
    struct termios original, config;
    struct serial_struct port;
    int modem, loop = TIOCM_LOOP, rc = -1;
    if (tcgetattr(fd, &original) || ioctl(fd, TIOCGSERIAL, &port) ||
        ioctl(fd, TIOCMGET, &modem))
        goto close_port;
    config = original;
    cfmakeraw(&config);
    config.c_cflag |= CREAD | CLOCAL;
    cfsetispeed(&config, B115200);
    cfsetospeed(&config, B115200);
    if (tcsetattr(fd, TCSANOW, &config))
        goto close_port;
    if (tcflush(fd, TCIOFLUSH) || ioctl(fd, TIOCMBIS, &loop))
        goto restore;
    struct timespec start, now;
    if (clock_gettime(CLOCK_MONOTONIC, &start))
        goto restore;
    uint32_t sent[] = {0x33444d44, (uint32_t)start.tv_sec, (uint32_t)start.tv_nsec, 0xa75ac38e};
    uint8_t received[sizeof(sent)];
    size_t used = 0;
    long long before = irq_count(port.irq);
    if (before < 0 || write(fd, sent, sizeof(sent)) != sizeof(sent))
        goto restore;
    while (used < sizeof(received)) {
        struct pollfd fds[] = {{.fd=fd, .events=POLLIN}};
        if (clock_gettime(CLOCK_MONOTONIC, &now) || now.tv_sec - start.tv_sec >= 4)
            goto restore;
        if (poll(fds, 1, 100) <= 0)
            continue;
        ssize_t n = read(fd, received + used, sizeof(received) - used);
        if (n > 0)
            used += n;
        else if (n < 0 && errno != EAGAIN && errno != EINTR)
            goto restore;
    }
    long long after = irq_count(port.irq);
    if (!memcmp(sent, received, sizeof(sent)) && after > before) {
        printf("APOLLO_DOMD uart3-loopback tty=%s ipa=0x34010000 linux_irq=%d irq_before=%lld irq_after=%lld bytes=%zu nonce=%08" PRIx32 "\n",
               tty, port.irq, before, after, used, sent[2]);
        rc = 0;
    }
restore:
    ioctl(fd, TIOCMSET, &modem);
    tcsetattr(fd, TCSANOW, &original);
close_port:
    close(fd);
    return rc;
}

int main(void)
{
    glob_t paths = {0};
    int rc = 1;
    if (glob("/sys/class/tty/ttyS[0-9]*", 0, NULL, &paths) == 0) {
        for (size_t i = 0; i < paths.gl_pathc; i++) {
            if (!assigned_uart(paths.gl_pathv[i]))
                continue;
            const char *name = strrchr(paths.gl_pathv[i], '/') + 1;
            rc = probe(name) ? 1 : 0;
            if (rc)
                printf("APOLLO_DOMD uart3-error tty=%s ipa=0x34010000\n", name);
            globfree(&paths);
            return rc;
        }
    }
    globfree(&paths);
    puts("APOLLO_DOMD uart3-unavailable ipa=0x34010000");
    return rc;
}
