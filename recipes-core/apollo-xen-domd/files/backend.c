// SPDX-License-Identifier: MIT
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <yajl/yajl_tree.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <xenstore.h>

#define QMP_PATH "/run/apollo-virtio.qmp"
#define DISK_PATH "/usr/share/apollo-xen-domd/readonly.img"
#define DEVICES 2

struct binding {
    unsigned int frontend;
    unsigned int generation;
    bool quiesce;
};

enum bus_state { INITIALISING = 1, CONNECTED = 4, CLOSING = 5, CLOSED = 6 };

/* Update only from the running supervisor. A stalled loop leaves the previous
 * value visible even if PID 1 or the device model continues executing. */
static void heartbeat(struct xs_handle *xs, unsigned int self)
{
    static time_t next;
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) || now.tv_sec < next)
        return;
    next = now.tv_sec + 2;
    char path[96], value[32];
    snprintf(path, sizeof(path), "/local/domain/%u/data/apollo/heartbeat", self);
    int len = snprintf(value, sizeof(value), "%lld", (long long)now.tv_sec);
    xs_write(xs, XBT_NULL, path, value, len);
}

static bool parse_number(const char *text, unsigned int *value)
{
    char *end;
    if (!text || !*text || strspn(text, "0123456789") != strlen(text))
        return false;
    errno = 0;
    unsigned long n = strtoul(text, &end, 10);
    if (errno || *end || !n || n > UINT_MAX)
        return false;
    *value = n;
    return true;
}

static bool read_number(struct xs_handle *xs, xs_transaction_t tx,
                        const char *key, unsigned int *value)
{
    char *text = xs_read(xs, tx, key, NULL);
    bool ok = parse_number(text, value);
    free(text);
    return ok;
}

static bool same_string(struct xs_handle *xs, xs_transaction_t tx,
                        const char *key, const char *expected)
{
    char *value = xs_read(xs, tx, key, NULL);
    bool matches = value && !strcmp(value, expected);
    free(value);
    return matches;
}

/* DomC owns the manifest and grants DomD model privileges for this frontend. */
static bool read_binding(struct xs_handle *xs, xs_transaction_t tx, unsigned int self,
                         struct binding *binding)
{
    char key[160];
    snprintf(key, sizeof(key), "/local/domain/%u/apollo/virtio/frontend-id", self);
    if (!read_number(xs, tx, key, &binding->frontend) || binding->frontend >= 0x7ff0 ||
        binding->frontend == self)
        return false;
    snprintf(key, sizeof(key), "/local/domain/%u/apollo/virtio/generation", self);
    if (!read_number(xs, tx, key, &binding->generation))
        return false;
    unsigned int request;
    snprintf(key, sizeof(key), "/local/domain/%u/apollo/virtio/quiesce", self);
    binding->quiesce = read_number(xs, tx, key, &request) && request == binding->generation;
    for (unsigned int i = 0; i < DEVICES; i++) {
        char expected[128];
        snprintf(key, sizeof(key), "/local/domain/%u/device/virtio/%u/backend",
                 binding->frontend, i);
        snprintf(expected, sizeof(expected), "/local/domain/%u/backend/virtio/%u/%u",
                 self, binding->frontend, i);
        if (!same_string(xs, tx, key, expected))
            return false;
        snprintf(key, sizeof(key), "/local/domain/%u/device/virtio/%u/backend-id",
                 binding->frontend, i);
        unsigned int id;
        if (!read_number(xs, tx, key, &id) || id != self)
            return false;
    }
    return true;
}

static bool current_binding(struct xs_handle *xs, unsigned int self, struct binding *b)
{
    for (;;) {
        xs_transaction_t t = xs_transaction_start(xs);
        if (!t)
            return false;
        bool ok = read_binding(xs, t, self, b);
        if (xs_transaction_end(xs, t, !ok))
            return ok;
        if (errno != EAGAIN)
            return false;
    }
}

static bool same_binding(const struct binding *a, const struct binding *b)
{
    return a->frontend == b->frontend && a->generation == b->generation;
}

/* A single transaction prevents clients observing a stale or partial generation. */
static bool publish(struct xs_handle *xs, unsigned int self,
                    const struct binding *bound, enum bus_state state, bool acknowledge)
{
    char path[160], value[32];
    for (;;) {
        xs_transaction_t t = xs_transaction_start(xs);
        if (!t)
            return false;
        struct binding current;
        bool ok = read_binding(xs, t, self, &current) && same_binding(&current, bound);
        if (ok && state == CONNECTED && current.quiesce)
            ok = false;
        for (unsigned int i = 0; ok && i < DEVICES; i++) {
            snprintf(path, sizeof(path), "/local/domain/%u/backend/virtio/%u/%u/state",
                     self, bound->frontend, i);
            int len = snprintf(value, sizeof(value), "%u", (unsigned int)state);
            ok = xs_write(xs, t, path, value, len);
        }
        if (ok) {
            snprintf(path, sizeof(path), "/local/domain/%u/apollo/virtio/ready", self);
            int len = state == CONNECTED ? snprintf(value, sizeof(value), "%u", bound->generation) : 0;
            ok = xs_write(xs, t, path, value, len);
        }
        if (ok && acknowledge && state == CLOSED && current.quiesce) {
            snprintf(path, sizeof(path), "/local/domain/%u/apollo/virtio/quiesced", self);
            int len = snprintf(value, sizeof(value), "%u", bound->generation);
            ok = xs_write(xs, t, path, value, len);
        }
        if (xs_transaction_end(xs, t, !ok))
            return ok;
        if (errno != EAGAIN)
            return false;
    }
}

static bool frontend_quiesced(struct xs_handle *xs, const struct binding *bound)
{
    xs_transaction_t t = xs_transaction_start(xs);
    if (!t)
        return false;
    bool ok = true;
    for (unsigned int i = 0; i < DEVICES && ok; i++) {
        char path[160];
        unsigned int ack;
        snprintf(path, sizeof(path), "/local/domain/%u/device/virtio/%u/quiesced",
                 bound->frontend, i);
        ok = read_number(xs, t, path, &ack) && ack == bound->generation;
    }
    return xs_transaction_end(xs, t, !ok) && ok;
}

static pid_t launch(const struct binding *b)
{
    char target[16];
    snprintf(target, sizeof(target), "%u", b->frontend);
    unlink(QMP_PATH);
    pid_t pid = fork();
    if (pid == 0) {
        execlp("qemu-system-aarch64", "qemu-system-aarch64",
               "-machine", "xenpvh", "-xen-domid", target, "-xen-attach",
               "-m", "64M", "-smp", "1", "-nodefaults", "-display", "none",
               "-monitor", "none", "-serial", "none", "-no-user-config",
               "-qmp", "unix:" QMP_PATH ",server=on,wait=off",
               "-global", "virtio-mmio.force-legacy=false",
               "-object", "rng-random,id=entropy,filename=/dev/urandom",
               "-device", "virtio-rng-device,id=apollo-rng,rng=entropy,iommu_platform=on",
               "-drive", "if=none,id=sector,file=" DISK_PATH ",format=raw,readonly=on",
               "-device", "virtio-blk-device,id=apollo-block,drive=sector,iommu_platform=on",
               (char *)NULL);
        perror("APOLLO_DOMD exec qemu-system-aarch64");
        _exit(127);
    }
    return pid;
}

static yajl_val qmp_message(FILE *stream)
{
    /* QMP is a newline-delimited protocol. These replies have bounded size. */
    char buf[8192];
    while (fgets(buf, sizeof(buf), stream)) {
        if (!strchr(buf, '\n'))
            return NULL;
        yajl_val msg = yajl_tree_parse(buf, NULL, 0);
        if (!msg)
            return NULL;
        const char *event[] = {"event", NULL};
        if (!yajl_tree_get(msg, event, yajl_t_any))
            return msg;
        yajl_tree_free(msg);
    }
    return NULL;
}

static bool qmp_check(FILE *reader, FILE *writer, const char *command, const char *field)
{
    if (fprintf(writer, "%s\r\n", command) < 0 || fflush(writer))
        return false;
    yajl_val msg = qmp_message(reader);
    if (!msg)
        return false;
    const char *result[] = {"return", field, NULL};
    bool ok = yajl_tree_get(msg, result, field || strstr(command, "qom-get") ?
                            yajl_t_true : yajl_t_object) != NULL;
    yajl_tree_free(msg);
    return ok;
}

static bool qmp(bool quit)
{
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return false;
    struct sockaddr_un address = {.sun_family = AF_UNIX, .sun_path = QMP_PATH};
    struct timeval timeout = {.tv_sec = 2};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    if (connect(fd, (struct sockaddr *)&address, sizeof(address))) {
        close(fd);
        return false;
    }
    int out = dup(fd);
    FILE *reader = fdopen(fd, "r");
    FILE *writer = out < 0 ? NULL : fdopen(out, "w");
    bool ok = false;
    if (reader && writer) {
        yajl_val greeting = qmp_message(reader);
        const char *caps[] = {"QMP", NULL};
        ok = greeting && yajl_tree_get(greeting, caps, yajl_t_object);
        if (greeting)
            yajl_tree_free(greeting);
        ok = ok && qmp_check(reader, writer, "{\"execute\":\"qmp_capabilities\"}", NULL);
        if (quit)
            ok = ok && qmp_check(reader, writer, "{\"execute\":\"quit\"}", NULL);
        else
            ok = ok && qmp_check(reader, writer, "{\"execute\":\"query-status\"}", "running") &&
             qmp_check(reader, writer, "{\"execute\":\"qom-get\",\"arguments\":{\"path\":\"/machine/peripheral/apollo-rng\",\"property\":\"realized\"}}", NULL) &&
             qmp_check(reader, writer, "{\"execute\":\"qom-get\",\"arguments\":{\"path\":\"/machine/peripheral/apollo-block\",\"property\":\"realized\"}}", NULL);
    }
    if (reader)
        fclose(reader);
    else
        close(fd);
    if (writer)
        fclose(writer);
    else if (out >= 0)
        close(out);
    return ok;
}

static void stop_child(pid_t pid)
{
    int status;
    if (waitpid(pid, &status, WNOHANG) != 0)
        return;
    kill(pid, SIGTERM);
    for (int i = 0; i < 50; i++) {
        if (waitpid(pid, &status, WNOHANG) != 0)
            return;
        usleep(100000);
    }
    kill(pid, SIGKILL);
    waitpid(pid, &status, 0);
}

static bool serve(struct xs_handle *xs, unsigned int self, const struct binding *b)
{
    if (!publish(xs, self, b, INITIALISING, false))
        return false;
    pid_t pid = launch(b);
    if (pid < 0) {
        perror("APOLLO_DOMD fork");
        return false;
    }
    bool ready = false, closing = false, acknowledged = false;
    unsigned int waiting = 0;
    int status;
    while (waitpid(pid, &status, WNOHANG) == 0) {
        heartbeat(xs, self);
        struct binding now;
        if (!current_binding(xs, self, &now)) {
            /* A transient store outage must not interrupt an attached FE. */
            sleep(1);
            continue;
        }
        if (!same_binding(&now, b))
            break;
        if (now.quiesce) {
            if (!closing)
                closing = publish(xs, self, b, CLOSING, false);
            if (closing && frontend_quiesced(xs, b)) {
                acknowledged = true;
                qmp(true);
                break;
            }
        } else if (!ready) {
            ready = qmp(false) && publish(xs, self, b, CONNECTED, false);
            if (ready)
                printf("APOLLO_DOMD backend-ready domid=%u frontend=%u generation=%u rng=1 block_ro=1\n",
                       self, b->frontend, b->generation);
            else if (++waiting >= 30)
                break;
        }
        sleep(1);
    }
    stop_child(pid);
    publish(xs, self, b, CLOSED, acknowledged);
    printf("APOLLO_DOMD backend-stopped frontend=%u generation=%u quiesced=%u\n",
           b->frontend, b->generation, acknowledged);
    return ready || acknowledged;
}

/* No child is serving MMIO. State 6 makes the FE retire grants without reset. */
static void quiesce_offline(struct xs_handle *xs, unsigned int self,
                           const struct binding *b)
{
    char key[128];
    unsigned int completed;
    snprintf(key, sizeof(key), "/local/domain/%u/apollo/virtio/quiesced", self);
    if (read_number(xs, XBT_NULL, key, &completed) && completed == b->generation)
        return;
    if (!publish(xs, self, b, CLOSED, false))
        return;

    for (;;) {
        heartbeat(xs, self);
        struct binding now;
        if (current_binding(xs, self, &now)) {
            if (!same_binding(&now, b) || !now.quiesce)
                return;
            if (frontend_quiesced(xs, b) && publish(xs, self, b, CLOSED, true)) {
                printf("APOLLO_DOMD offline-quiesced frontend=%u generation=%u\n",
                       b->frontend, b->generation);
                return;
            }
        }
        sleep(1);
    }
}

int main(void)
{
    signal(SIGPIPE, SIG_IGN);
    setvbuf(stdout, NULL, _IOLBF, 0);
    struct xs_handle *xs = NULL;
    unsigned int self = 0;
    while (!self) {
        xs = xs_open(0);
        if (xs && read_number(xs, XBT_NULL, "domid", &self) && self < 0x7ff0)
            break;
        self = 0;
        if (xs)
            xs_close(xs);
        sleep(1);
    }
    char key[128];
    snprintf(key, sizeof(key), "/local/domain/%u/data/apollo/ready", self);
    while (!xs_write(xs, XBT_NULL, key, "1", 1)) {
        heartbeat(xs, self);
        sleep(1);
    }
    printf("APOLLO_DOMD xenstore-ready domid=%u\n", self);
    struct binding stopped = {0};
    for (;;) {
        heartbeat(xs, self);
        struct binding b;
        if (current_binding(xs, self, &b)) {
            if (b.quiesce)
                quiesce_offline(xs, self, &b);
            else if (!same_binding(&stopped, &b) && serve(xs, self, &b))
                stopped = b;
        }
        sleep(1);
    }
}
