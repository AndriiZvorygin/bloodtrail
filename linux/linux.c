// The only file that talks to Linux. It only reads /proc and the clock: nothing here deletes, stops or connects to anything.
#define _GNU_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

// Times are 100 ns units since 1970, as in the rest of the program.
uint64_t bt_now(void) { struct timespec t; clock_gettime(CLOCK_REALTIME, &t); return (uint64_t)t.tv_sec * 10000000ull + (uint64_t)t.tv_nsec / 100ull; }
uint32_t bt_own_pid(void) { return (uint32_t)getpid(); }

// GNOME draws no frame around a Wayland window of this toolkit, so there the X11 way is used when it is offered.
void bt_prepare(void) {
    const char *d = getenv("XDG_CURRENT_DESKTOP"), *x = getenv("DISPLAY");
    if (d && strstr(d, "GNOME") && x && *x) unsetenv("WAYLAND_DISPLAY");
}

// Reads a small file whole and ends it with 0. -1 if it cannot be read.
static ssize_t slurp(const char *path, char *out, size_t cap) {
    int f = open(path, O_RDONLY | O_CLOEXEC); if (f < 0) return -1;
    size_t n = 0; ssize_t r = 0;
    while (n < cap - 1 && ((r = read(f, out + n, cap - 1 - n)) > 0 || (r < 0 && errno == EINTR))) if (r > 0) n += (size_t)r;
    close(f); if (r < 0) return -1;
    out[n] = 0; return (ssize_t)n;
}

static uint64_t one_tick(void) { static uint64_t v; if (!v) v = 10000000ull / (uint64_t)sysconf(_SC_CLK_TCK); return v; }

// Kept after the first reading: the kernel moves it when the clock is corrected, and start times must not move.
static uint64_t boot(void) {
    static uint64_t v; if (v) return v;
    FILE *f = fopen("/proc/stat", "re"); if (!f) return 0;
    char *line = NULL; size_t cap = 0; unsigned long long s;
    while (getline(&line, &cap, f) > 0) if (sscanf(line, "btime %llu", &s) == 1) { v = s * 10000000ull; break; }
    free(line); fclose(f); return v;
}

// Used is what programs could not get: total minus available, as in `free`.
int32_t bt_memory(uint64_t *total, uint64_t *used) {
    char b[8192]; if (slurp("/proc/meminfo", b, sizeof b) < 0) return 0;
    char *t = strstr(b, "MemTotal:"), *a = strstr(b, "MemAvailable:"); unsigned long long x, y;
    if (!t || !a || sscanf(t, "MemTotal: %llu", &x) != 1 || sscanf(a, "MemAvailable: %llu", &y) != 1 || y > x) return 0;
    *total = x * 1024; *used = (x - y) * 1024; return 1;
}

// (idle, system including idle, user). Waiting for a disk is idle.
int32_t bt_cpu(uint64_t *idle, uint64_t *kernel, uint64_t *user) {
    char b[512]; unsigned long long v[8] = { 0 };
    if (slurp("/proc/stat", b, sizeof b) < 0) return 0;
    if (sscanf(b, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) < 4) return 0;
    *idle = (v[3] + v[4]) * one_tick();
    *kernel = *idle + (v[2] + v[5] + v[6] + v[7]) * one_tick();
    *user = (v[0] + v[1]) * one_tick(); return 1;
}

int32_t bt_disk(uint64_t *avail, uint64_t *total) {
    struct statvfs s; if (statvfs("/", &s) != 0) return 0;
    *avail = (uint64_t)s.f_bavail * s.f_frsize; *total = (uint64_t)s.f_blocks * s.f_frsize; return 1;
}

typedef struct { uint64_t parent, born, cpu; int kernel; char name[16]; } Stat;

// 0 if it is gone or already ended.
static int stat_of(uint32_t pid, Stat *o) {
    char p[64], b[1024]; snprintf(p, sizeof p, "/proc/%u/stat", pid);
    if (slurp(p, b, sizeof b) < 0) return 0;
    // The name may hold spaces and brackets, so the last bracket ends it.
    char *l = strchr(b, '('), *r = strrchr(b, ')'); if (!l || !r || r < l) return 0;
    char state; unsigned long long parent, flags, ut, st, start;
    if (sscanf(r + 1, " %c %llu %*d %*d %*d %*d %llu %*u %*u %*u %*u %llu %llu %*d %*d %*d %*d %*d %*d %llu", &state, &parent, &flags, &ut, &st, &start) != 6) return 0;
    if (state == 'Z' || state == 'X') return 0;
    memset(o, 0, sizeof *o); size_t n = (size_t)(r - l - 1); if (n > 16) n = 16; memcpy(o->name, l + 1, n);
    o->parent = parent; o->kernel = (flags & 0x00200000ull) != 0; // PF_KTHREAD
    o->cpu = (ut + st) * one_tick(); o->born = boot() + start * one_tick(); return 1;
}

static uint32_t pid_of(const char *s) { if (!isdigit((unsigned char)*s)) return 0; char *e; unsigned long v = strtoul(s, &e, 10); return *e ? 0 : (uint32_t)v; }

// Nine numbers each: pid, parent, user, start, cpu, memory, readable, and the short name in two.
// Memory is what is the process's own: resident less shared. Returns how many there are, which may be more than fit; -1 if /proc is closed.
int64_t bt_procs(uint64_t *out, size_t cap) {
    DIR *d = opendir("/proc"); if (!d) return -1;
    if (boot() == 0) { closedir(d); return -1; }
    int64_t count = 0; struct dirent *e; uint64_t page = (uint64_t)sysconf(_SC_PAGESIZE);
    while ((e = readdir(d))) {
        uint32_t pid = pid_of(e->d_name); Stat s; if (!pid || !stat_of(pid, &s)) continue;
        if ((size_t)(count + 1) * 9 <= cap) {
            uint64_t *o = out + count * 9; memset(o, 0, 72);
            char p[64], b[128]; struct stat who; unsigned long long res, shared;
            snprintf(p, sizeof p, "/proc/%u", pid); if (stat(p, &who) != 0) continue;
            o[0] = pid; o[1] = s.parent; o[2] = who.st_uid; o[3] = s.born; o[4] = s.cpu;
            snprintf(p, sizeof p, "/proc/%u/statm", pid);
            if (!s.kernel && slurp(p, b, sizeof b) > 0 && sscanf(b, "%*u %llu %llu", &res, &shared) == 2 && res > 0) { o[5] = (res > shared ? res - shared : 0) * page; o[6] = 1; }
            memcpy(o + 7, s.name, 16);
        }
        count++;
    }
    closedir(d); return count;
}

// 0 for programs of other users: Linux shows their files only to an administrator.
uint64_t bt_path(uint32_t pid, uint8_t *out, size_t cap) {
    char p[64]; snprintf(p, sizeof p, "/proc/%u/exe", pid);
    ssize_t n = readlink(p, (char *)out, cap); if (n <= 0 || (size_t)n >= cap) return 0;
    static const char gone[] = " (deleted)"; size_t g = sizeof gone - 1; // updated while running
    if ((size_t)n > g && !memcmp(out + n - g, gone, g)) n -= (ssize_t)g;
    return (uint64_t)n;
}

uint64_t bt_started(uint32_t pid) { Stat s; return stat_of(pid, &s) ? s.born : 0; }

typedef struct { uint64_t inode; uint32_t pid; uint8_t rec[20]; } Sock;
static int by_inode(const void *a, const void *b) { uint64_t x = ((const Sock *)a)->inode, y = ((const Sock *)b)->inode; return x < y ? -1 : x > y; }

static int table(const char *path, int v4, Sock **s, size_t *n, size_t *cap) {
    FILE *f = fopen(path, "re"); if (!f) return errno == ENOENT; // no IPv6 on this machine
    char *line = NULL; size_t room = 0; int ok = 1, first = 1;
    while (getline(&line, &room, f) > 0) {
        if (first) { first = 0; continue; }
        char far[33]; unsigned port, state; unsigned long long inode;
        if (sscanf(line, " %*d: %*[0-9A-Fa-f]:%*x %32[0-9A-Fa-f]:%x %x %*x:%*x %*x:%*x %*x %*u %*u %llu", far, &port, &state, &inode) != 4) { ok = 0; continue; }
        if (state != 1) continue; // established
        if (*n == *cap) { size_t c = *cap ? *cap * 2 : 128; Sock *m = realloc(*s, c * sizeof **s); if (!m) { ok = 0; break; } *s = m; *cap = c; }
        Sock *k = *s + (*n)++; memset(k, 0, sizeof *k); k->inode = inode;
        k->rec[0] = v4 ? 4 : 6; k->rec[2] = (uint8_t)(port >> 8); k->rec[3] = (uint8_t)port;
        // Each group of eight digits is one number in the machine's own byte order.
        for (int i = 0; i < (v4 ? 1 : 4); i++) { char w[9]; memcpy(w, far + i * 8, 8); w[8] = 0; uint32_t x = (uint32_t)strtoul(w, NULL, 16); memcpy(k->rec + 4 + i * 4, &x, 4); }
    }
    free(line); fclose(f); return ok;
}

// Every open TCP connection, 24 bytes each: owner's pid (0 if Linux hides it), then 4 or 6, 0, port, address.
// Returns how many there are, which may be more than fit; -1 if they could not all be read.
int64_t bt_tcp(uint8_t *out, size_t cap) {
    Sock *s = NULL; size_t n = 0, room = 0;
    int ok = table("/proc/net/tcp", 1, &s, &n, &room) & table("/proc/net/tcp6", 0, &s, &n, &room);
    if (!ok) { free(s); return -1; }
    if (n) {
        qsort(s, n, sizeof *s, by_inode);
        DIR *d = opendir("/proc"); struct dirent *e;
        while (d && (e = readdir(d))) {
            uint32_t pid = pid_of(e->d_name); if (!pid) continue;
            char p[64]; snprintf(p, sizeof p, "/proc/%u/fd", pid); DIR *q = opendir(p); if (!q) continue;
            struct dirent *g;
            while ((g = readdir(q))) {
                char l[64]; ssize_t r = readlinkat(dirfd(q), g->d_name, l, sizeof l - 1); if (r <= 0) continue;
                l[r] = 0; unsigned long long inode; if (sscanf(l, "socket:[%llu]", &inode) != 1) continue;
                Sock want = { .inode = inode }, *hit = bsearch(&want, s, n, sizeof *s, by_inode);
                // A socket shared after a fork counts once, for the first holder.
                if (hit && inode && (hit->pid == 0 || pid < hit->pid)) hit->pid = pid;
            }
            closedir(q);
        }
        if (d) closedir(d);
    }
    for (size_t i = 0; i < n && (i + 1) * 24 <= cap; i++) { memcpy(out + i * 24, &s[i].pid, 4); memcpy(out + i * 24 + 4, s[i].rec, 20); }
    free(s); return (int64_t)n;
}
