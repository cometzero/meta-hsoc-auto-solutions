// SPDX-License-Identifier: MIT
/* Submit v15 command streams through the QBox AW0 aperture. */
#include <err.h>
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <unistd.h>
#include "tmex_kernels.h"

enum { ID, BASE, COUNT, SUBMIT, STATUS, MASK, TTBR_LO, TTBR_HI, FAULT, VA_LO, VA_HI };
enum { SPD = 0x100, FAU = 0x200, CODE = 0x400, A = 0x800, B = 0x900, OUT = 0x1000 };
enum { PAGE = 4096, DATA = 65536, READ_ONLY = 0x80 };
static volatile uint32_t *regs, *mem;
static volatile uint64_t *ptes;
static int fd;

static void map_dma(unsigned index)
{
    char path[80];
    unsigned long long pa;
    snprintf(path, sizeof(path), "/sys/class/uio/uio%u/maps/map1/addr", index);
    FILE *f = fopen(path, "r");
    if (!f && errno == ENOENT) return; /* Earlier DTs expose only local memory. */
    if (!f) err(1, "%s", path);
    if (fscanf(f, "%llx", &pa) != 1 || pa != 0x890000000ULL)
        errx(1, "Unexpected tmex-csf DMA address");
    fclose(f);
    volatile uint64_t *tables = mmap(NULL, 2 * DATA, PROT_READ | PROT_WRITE,
                                     MAP_SHARED, fd, getpagesize());
    if (tables == MAP_FAILED) err(1, "mmap DMA");

    /* Four 4 KiB LPAE levels. GPU VA 0..65535 maps to the upper 64 KiB. */
    for (unsigned i = 0; i < 4 * PAGE / 8; i++) tables[i] = 0;
    for (unsigned i = 0; i < 3; i++)
        tables[i * PAGE / 8] = (pa + (i + 1) * PAGE) | 3;
    ptes = tables + 3 * PAGE / 8;
    for (unsigned i = 0; i < DATA / PAGE; i++)
        ptes[i] = (pa + DATA + i * PAGE) | 0xe43;
    mem = (volatile uint32_t *)(tables + DATA / 8);
    regs[TTBR_HI] = pa >> 32;
    regs[TTBR_LO] = (uint32_t)pa;
}

static void open_queue(void)
{
    glob_t paths;
    char name[64], dev[64];
    unsigned index = 0;
    if (glob("/sys/class/uio/uio*/name", 0, NULL, &paths))
        errx(1, "No UIO device, check panthor-control.service");
    fd = -1;
    for (size_t i = 0; i < paths.gl_pathc; i++) {
        FILE *f = fopen(paths.gl_pathv[i], "r");
        if (!f) continue;
        int match = fgets(name, sizeof(name), f) && !strcmp(name, "tmex-csf\n");
        fclose(f);
        if (match && sscanf(paths.gl_pathv[i], "/sys/class/uio/uio%u/name", &index) == 1) {
            snprintf(dev, sizeof(dev), "/dev/uio%u", index);
            fd = open(dev, O_RDWR);
            if (fd < 0) err(1, "%s", dev);
            break;
        }
    }
    globfree(&paths);
    if (fd < 0) errx(1, "tmex-csf not found");
    if (flock(fd, LOCK_EX | LOCK_NB)) err(1, "tmex-csf lock");
    regs = mmap(NULL, 0x20000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (regs == MAP_FAILED) err(1, "mmap");
    if (regs[ID] != 0x31534351) errx(1, "Unsupported AW0 interface");
    mem = regs + 0x10000 / 4;
    regs[MASK] = 0;
    regs[STATUS] = ~0u;
    map_dma(index);
    printf("QBox TMEx CSF v15 on %s\n", dev);
}

static void put64(unsigned offset, uint64_t value)
{
    mem[offset / 4] = (uint32_t)value;
    mem[offset / 4 + 1] = value >> 32;
}

static void submit(unsigned count, unsigned expected)
{
    uint32_t enable = 1, irq;
    struct pollfd event = { .fd = fd, .events = POLLIN };
    regs[BASE] = 0;
    regs[COUNT] = count;
    regs[MASK] = ptes ? 31 : 15;
    if (write(fd, &enable, sizeof(enable)) != sizeof(enable)) err(1, "enable IRQ");
    regs[SUBMIT] = 1;
    if (poll(&event, 1, 60000) != 1 || !(event.revents & POLLIN))
        errx(1, "AW0 IRQ timeout, status=%#x", regs[STATUS]);
    if (read(fd, &irq, sizeof(irq)) != sizeof(irq)) err(1, "read IRQ");
    uint32_t status = regs[STATUS];
    if (status == 16 && ptes) {
        uint32_t fault = regs[FAULT];
        uint64_t va = regs[VA_LO] | ((uint64_t)regs[VA_HI] << 32);
        if (fault != 0x3cb || va != OUT || mem[OUT / 4] != UINT32_MAX)
            errx(1, "Unexpected DMA fault=%#x va=%#llx", fault, (unsigned long long)va);
        printf("TMEx DMA fault=%#x va=%#llx\n", fault, (unsigned long long)va);
    }
    regs[STATUS] = status;
    regs[MASK] = 0;
    if (status != expected || regs[STATUS])
        errx(1, "AW0 status=%#x, expected=%#x", status, expected);
    printf("AW0 irq=%u status=%u\n", irq, status);
}

static void dispatch(const uint64_t *program, size_t bytes, unsigned x, unsigned y, unsigned words)
{
    // v15 SPD with 32 work registers, preload global X and Y, one thread per group.
    put64(SPD, 0x0000000300300018ULL);
    put64(SPD + 8, CODE);
    put64(SPD + 16, 0);
    put64(SPD + 24, 0);
    put64(FAU, OUT);
    put64(FAU + 8, A);
    put64(FAU + 16, B);
    for (size_t i = 0; i < bytes / 8; i++) put64(CODE + i * 8, program[i]);
    for (unsigned i = 0; i < x * y; i++) mem[OUT / 4 + i] = 0xffffffff;
    // MOVE48 and MOVE32 to COMPUTE SRs, then RUN_COMPUTE (task increment 1).
    put64(0,  0x0108000000000000ULL | FAU);
    put64(8,  0x0209000000000000ULL | (words << 24));
    put64(16, 0x0110000000000000ULL | SPD | 3);
    put64(24, 0x0221000000000000ULL);
    put64(32, 0x0225000000000000ULL | x);
    put64(40, 0x0226000000000000ULL | y);
    put64(48, 0x0227000000000001ULL);
    put64(56, 0x0400000000000001ULL);
    if (ptes && program == hello) {
        ptes[OUT / PAGE] |= READ_ONLY;
        submit(8, 16);
        ptes[OUT / PAGE] &= ~(uint64_t)READ_ONLY;
    }
    submit(8, 1);
}

static void matrix(const char *s, float *v)
{
    for (int i = 0; i < 8; i++) {
        char *end;
        long n = strtol(s, &end, 10);
        if (s == end || n < -99 || n > 99 || *end != (i == 7 ? 0 : ','))
            errx(1, "Expected eight comma-separated integers in [-99,99]");
        v[i] = n;
        s = end + 1;
    }
}

int main(int argc, char **argv)
{
    float a[8], b[8], result[4];
    if (argc != 1 && argc != 3) errx(1, "Usage: tmex-compute [A_2x4 B_4x2]");
    matrix(argc == 3 ? argv[1] : "1,2,3,4,5,6,7,8", a);
    matrix(argc == 3 ? argv[2] : "1,2,3,4,5,6,7,8", b);
    open_queue();
    // Invalid opcodes must fault and the queue must recover after acknowledgement.
    put64(0, UINT64_MAX);
    submit(1, 2);
    dispatch(hello, sizeof(hello), 1, 1, 1);
    if (mem[OUT / 4] != 1234) errx(1, "hello mismatch");
    dispatch(fill, sizeof(fill), 256, 1, 1);
    for (int i = 0; i < 256; i++)
        if (mem[OUT / 4 + i] != (unsigned)i) errx(1, "fill mismatch at %d", i);
    for (int i = 0; i < 8; i++) {
        uint32_t bits;
        memcpy(&bits, &a[i], 4);
        mem[A / 4 + i] = bits;
        memcpy(&bits, &b[i], 4);
        mem[B / 4 + i] = bits;
    }
    dispatch(multiply, sizeof(multiply), 2, 2, 3);
    if (ptes) {
        regs[TTBR_LO] = 0;
        regs[TTBR_HI] = 0;
    }
    for (int i = 0; i < 4; i++) {
        uint32_t bits = mem[OUT / 4 + i];
        memcpy(&result[i], &bits, 4);
        float expected = 0;
        for (int j = 0; j < 4; j++) expected += a[i / 2 * 4 + j] * b[j * 2 + i % 2];
        if (result[i] != expected) errx(1, "matrix mismatch at %d", i);
    }
    printf("PASS TMEx hello=1234 array=256 matrix=[%.0f, %.0f, %.0f, %.0f]\n",
           result[0], result[1], result[2], result[3]);
    return 0;
}
