typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned int   u32;
#define NULL ((void *)0)

static inline void outb(u16 p, u8 v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static inline u8   inb(u16 p)        { u8 v; __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline u32  irq_save(void)    { u32 f; __asm__ volatile("pushf; pop %0; cli" : "=r"(f) :: "memory"); return f; }
static inline void irq_restore(u32 f){ if (f & 0x200) __asm__ volatile("sti" ::: "memory"); }

void *memset(void *d, int c, u32 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, u32 n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
static u32 strlen(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (u8)*a - (u8)*b; }
static void strcopy(char *d, const char *s, u32 max) { u32 i = 0; while (s[i] && i < max - 1) { d[i] = s[i]; i++; } d[i] = 0; }
static char lower(char c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
static int mengandung(const char *teks, const char *kata) {
    for (; *teks; teks++) {
        const char *a = teks, *b = kata;
        while (*a && *b && lower(*a) == lower(*b)) { a++; b++; }
        if (!*b) return 1;
    }
    return 0;
}

static void serial_init(void) {
    outb(0x3F9, 0); outb(0x3FB, 0x80); outb(0x3F8, 1); outb(0x3F9, 0);
    outb(0x3FB, 3); outb(0x3FA, 0xC7); outb(0x3FC, 0x0B);
}
static void putc_raw(char c) {
    if (c == '\n') putc_raw('\r');
    while (!(inb(0x3FD) & 0x20)) ;
    outb(0x3F8, c);
}
static int  serial_has_char(void) { return inb(0x3FD) & 1; }
static char serial_getc(void)     { return inb(0x3F8); }

static void print_num(u32 v, int base, int is_signed) {
    char buf[12]; int i = 0;
    if (is_signed && (int)v < 0) { putc_raw('-'); v = (u32)(-(int)v); }
    if (v == 0) buf[i++] = '0';
    while (v) { buf[i++] = "0123456789abcdef"[v % base]; v /= base; }
    while (i--) putc_raw(buf[i]);
}
void kprintf(const char *fmt, ...) {
    u32 f = irq_save();
    __builtin_va_list ap; __builtin_va_start(ap, fmt);
    for (; *fmt; fmt++) {
        if (*fmt != '%') { putc_raw(*fmt); continue; }
        switch (*++fmt) {
        case 's': { const char *s = __builtin_va_arg(ap, const char *); while (*s) putc_raw(*s++); break; }
        case 'd': print_num(__builtin_va_arg(ap, u32), 10, 1); break;
        case 'u': print_num(__builtin_va_arg(ap, u32), 10, 0); break;
        case 'x': print_num(__builtin_va_arg(ap, u32), 16, 0); break;
        case 'c': putc_raw((char)__builtin_va_arg(ap, int)); break;
        default:  putc_raw(*fmt);
        }
    }
    __builtin_va_end(ap);
    irq_restore(f);
}
static void pad(const char *s, int w) { kprintf("%s", s); for (int n = w - (int)strlen(s); n > 0; n--) putc_raw(' '); }

struct gdt_entry { u16 lim; u16 base_lo; u8 base_mid; u8 access; u8 gran; u8 base_hi; } __attribute__((packed));
struct idt_entry { u16 off_lo; u16 sel; u8 zero; u8 flags; u16 off_hi; } __attribute__((packed));
struct dt_ptr    { u16 limit; u32 base; } __attribute__((packed));
static struct gdt_entry gdt[3];
static struct idt_entry idt[256];

extern void irq0_stub(void), yield_stub(void);
extern void exc0(void), exc6(void), exc8(void), exc13(void), exc14(void);

static void gdt_init(void) {
    gdt[1] = (struct gdt_entry){0xFFFF, 0, 0, 0x9A, 0xCF, 0};
    gdt[2] = (struct gdt_entry){0xFFFF, 0, 0, 0x92, 0xCF, 0};
    struct dt_ptr gp = { sizeof(gdt) - 1, (u32)gdt };
    __asm__ volatile("lgdt %0\n ljmp $0x08,$1f\n 1: mov $0x10,%%ax\n mov %%ax,%%ds\n mov %%ax,%%es\n"
                     " mov %%ax,%%fs\n mov %%ax,%%gs\n mov %%ax,%%ss\n" :: "m"(gp) : "ax", "memory");
}
static void idt_set(int n, void (*h)(void)) {
    u32 a = (u32)h;
    idt[n].off_lo = a & 0xFFFF; idt[n].sel = 0x08; idt[n].zero = 0; idt[n].flags = 0x8E; idt[n].off_hi = a >> 16;
}
static void idt_init(void) {
    idt_set(0, exc0); idt_set(6, exc6); idt_set(8, exc8); idt_set(13, exc13); idt_set(14, exc14);
    idt_set(32, irq0_stub);
    idt_set(0x80, yield_stub);
    struct dt_ptr ip = { sizeof(idt) - 1, (u32)idt };
    __asm__ volatile("lidt %0" :: "m"(ip));
}
static void pic_pit_init(void) {
    outb(0x20, 0x11); outb(0xA0, 0x11); outb(0x21, 0x20); outb(0xA1, 0x28);
    outb(0x21, 4); outb(0xA1, 2); outb(0x21, 1); outb(0xA1, 1);
    outb(0x21, 0xFE); outb(0xA1, 0xFF);
    outb(0x43, 0x36); outb(0x40, 11931 & 0xFF); outb(0x40, 11931 >> 8);
}
void exc_handler(u32 n) { kprintf("\n[PANIC] CPU exception %d\n", n); for (;;) __asm__("cli; hlt"); }

enum { T_UNUSED, T_NEW, T_READY, T_RUNNING, T_WAITING, T_TERMINATED };
static const char *state_name[] = { "-", "NEW", "READY", "RUNNING", "WAITING", "TERMINATED" };
#define MAX_THREADS 8
#define STACK_SIZE  8192
#define IDLE        1

typedef struct thread {
    int   id;
    char  name[12];
    int   state;
    u32   esp;
    u32   wake_tick;
    void *wait_obj;
    volatile u32 cpu_ticks;
    u32   burst;
    u32   done_tick;
    u8    stack[STACK_SIZE];
} thread_t;

static thread_t threads[MAX_THREADS];
static thread_t *cur;
static volatile u32 ticks, switches, sink;
static int algo = 1;
static u32 quantum = 10, slice;

static void yield(void) { __asm__ volatile("int $0x80" ::: "memory"); }
static void thread_exit(void) {
    irq_save();
    cur->state = T_TERMINATED;
    yield();
    for (;;) ;
}
static thread_t *thread_setup(thread_t *t, const char *name, void (*fn)(void *), void *arg) {
    t->id = (int)(t - threads); strcopy(t->name, name, sizeof(t->name));
    t->wake_tick = 0; t->wait_obj = NULL; t->cpu_ticks = 0; t->burst = 0; t->done_tick = 0;
    u32 *sp = (u32 *)(t->stack + STACK_SIZE);
    *--sp = (u32)arg;
    *--sp = (u32)thread_exit;
    *--sp = 0x202;
    *--sp = 0x08;
    *--sp = (u32)fn;
    for (int i = 0; i < 8; i++) *--sp = 0;
    t->esp = (u32)sp;
    t->state = T_NEW;
    return t;
}
static thread_t *thread_create(const char *name, void (*fn)(void *), void *arg, u32 burst) {
    u32 f = irq_save();
    thread_t *t = NULL;
    for (int i = 2; i < MAX_THREADS; i++)
        if (threads[i].state == T_UNUSED || threads[i].state == T_TERMINATED) { t = &threads[i]; break; }
    if (t) { thread_setup(t, name, fn, arg); t->burst = burst; }
    irq_restore(f);
    return t;
}
static void thread_start(thread_t *t) { u32 f = irq_save(); if (t && t->state == T_NEW) t->state = T_READY; irq_restore(f); }
static void thread_sleep(u32 n) {
    u32 f = irq_save();
    cur->wake_tick = ticks + n; cur->state = T_WAITING;
    irq_restore(f);
    yield();
}
static void thread_wait(thread_t *t) { while (t && t->state != T_TERMINATED) thread_sleep(1); }

static u32 sisa(thread_t *t) {
    if (!t->burst) return 0xFFFFFFFF;
    return t->cpu_ticks >= t->burst ? 0 : t->burst - t->cpu_ticks;
}
static void wake_sleepers(void) {
    for (int i = 0; i < MAX_THREADS; i++)
        if (threads[i].state == T_WAITING && threads[i].wake_tick && ticks >= threads[i].wake_tick) {
            threads[i].state = T_READY; threads[i].wake_tick = 0;
        }
}
static u32 schedule(u32 esp) {
    cur->esp = esp;
    if (cur->state == T_RUNNING) cur->state = T_READY;
    wake_sleepers();
    slice = 0;
    thread_t *next = NULL;
    int start = (int)(cur - threads);
    for (int k = 1; k <= MAX_THREADS; k++) {
        thread_t *t = &threads[(start + k) % MAX_THREADS];
        if (t->state != T_READY || t == &threads[IDLE]) continue;
        if (algo == 0) { next = t; break; }
        if (!next || sisa(t) < sisa(next)) next = t;
    }
    if (!next) next = &threads[IDLE];
    if (next != cur) switches++;
    next->state = T_RUNNING;
    cur = next;
    return next->esp;
}
u32 timer_handler(u32 esp) {
    ticks++; cur->cpu_ticks++; outb(0x20, 0x20);
    if (cur->burst && cur->cpu_ticks == cur->burst) cur->done_tick = ticks;
    if (algo == 0 && cur != &threads[IDLE] && cur->state == T_RUNNING && ++slice < quantum) {
        wake_sleepers();
        return esp;
    }
    return schedule(esp);
}
u32 yield_handler(u32 esp) { return schedule(esp); }

static void idle_fn(void *a) { (void)a; for (;;) __asm__ volatile("hlt"); }
static void threads_init(void) {
    threads[0].id = 0; strcopy(threads[0].name, "shell", sizeof(threads[0].name));
    threads[0].state = T_RUNNING; cur = &threads[0];
    thread_t *idle = thread_setup(&threads[IDLE], "idle", idle_fn, NULL);
    idle->state = T_READY;
}

typedef struct { const char *name; thread_t *owner; } mutex_t;
#define NMTX 4
static mutex_t mtx[NMTX] = { { "M0", NULL }, { "M1", NULL }, { "M2", NULL }, { "FS", NULL } };
static u32 dl_count, lock_total, lock_wait;
static int dl_auto = 1;

static void mutex_unlock(mutex_t *m);
static int ada_siklus(mutex_t *m) {
    thread_t *o = m->owner;
    for (int i = 0; o && i < MAX_THREADS; i++) {
        if (o == cur) return 1;
        mutex_t *w = o->wait_obj;
        o = w ? w->owner : NULL;
    }
    return 0;
}

static void mutex_lock(mutex_t *m) {
    u32 f = irq_save();
    while (m->owner) {
        if (dl_auto && ada_siklus(m)) {
            kprintf("Deadlock: %s minta %s (milik %s). Hentikan %s, kunci dilepas\n",
                    cur->name, m->name, m->owner->name, cur->name);
            dl_count++;
            for (int i = 0; i < NMTX; i++) if (mtx[i].owner == cur) mutex_unlock(&mtx[i]);
            cur->wait_obj = NULL;
            thread_exit();
        }
        lock_wait++;
        cur->wait_obj = m; cur->state = T_WAITING;
        irq_restore(f); yield(); f = irq_save();
    }
    m->owner = cur; cur->wait_obj = NULL; lock_total++;
    irq_restore(f);
}
static void mutex_unlock(mutex_t *m) {
    u32 f = irq_save();
    m->owner = NULL;
    for (int i = 0; i < MAX_THREADS; i++)
        if (threads[i].state == T_WAITING && threads[i].wait_obj == m) threads[i].state = T_READY;
    irq_restore(f);
}

#define BLK  256
#define NBLK 16
static u8 pool[NBLK][BLK];
static u8 used[NBLK];

static void *blk_alloc(void) {
    for (int i = 0; i < NBLK; i++)
        if (!used[i]) { used[i] = 1; memset(pool[i], 0, BLK); return pool[i]; }
    return NULL;
}
static int blk_free(void *p) {
    u32 off = (u32)p - (u32)pool;
    if (off >= sizeof(pool) || off % BLK || !used[off / BLK]) return -1;
    used[off / BLK] = 0;
    return 0;
}

typedef struct { char name[16]; char *data; u32 size; } file_t;
#define MAX_FILES 6
static file_t files[MAX_FILES];

static file_t *fs_find(const char *n) {
    for (int i = 0; i < MAX_FILES; i++)
        if (files[i].data && !strcmp(files[i].name, n)) return &files[i];
    return NULL;
}
static int fs_put(const char *n, const char *txt) {
    file_t *f = fs_find(n);
    if (!f) {
        for (int i = 0; i < MAX_FILES; i++) if (!files[i].data) { f = &files[i]; break; }
        if (!f) return -1;
        f->data = blk_alloc();
        if (!f->data) return -2;
        strcopy(f->name, n, sizeof(f->name));
    }
    strcopy(f->data, txt, BLK);
    f->size = strlen(f->data);
    return 0;
}
static int fs_write(const char *n, const char *txt) {
    mutex_lock(&mtx[3]);
    int r = fs_put(n, txt);
    mutex_unlock(&mtx[3]);
    return r;
}
static void fs_init(void) {
    fs_write("katalog.txt", "B01|Laskar Pelangi|A1\nB02|Bumi Manusia|A2\nB03|Sistem Operasi Modern|B1\n"
                            "B04|Algoritma dan Pemrograman|B2\nB05|Jaringan Komputer|C1\n");
    fs_write("info.txt", "PustakaOS: pencarian buku (id dan rak)\n");
}

static int is_admin, gagal;
static int need_admin(void) {
    if (is_admin) return 0;
    kprintf("Akses ditolak: perlu login admin\n");
    return 1;
}

static void show_threads(void) {
    kprintf("ID  NAMA      STATUS     CPU\tSISA\n");
    for (int i = 0; i < MAX_THREADS; i++) {
        thread_t *t = &threads[i];
        if (t->state == T_UNUSED) continue;
        kprintf("%d   ", t->id); pad(t->name, 10); pad(state_name[t->state], 11); kprintf("%u\t", t->cpu_ticks);
        if (t->burst) kprintf("%u\n", sisa(t)); else kprintf("-\n");
    }
}

static void cmd_ps(void) {
    int th = 0, mu = 0, bk = 0, fl = 0;
    for (int i = 0; i < MAX_THREADS; i++) if (threads[i].state != T_UNUSED && threads[i].state != T_TERMINATED) th++;
    for (int i = 0; i < NMTX; i++) if (mtx[i].owner) mu++;
    for (int i = 0; i < NBLK; i++) bk += used[i];
    for (int i = 0; i < MAX_FILES; i++) if (files[i].data) fl++;
    kprintf("1. Booting dan CLI       : aktif %u detik\n", ticks / 100);
    kprintf("2. Proses dan thread     : %d thread aktif\n", th);
    kprintf("3. Penjadwalan CPU       : %s, %u context switch\n", algo ? "SRTF" : "Round Robin", switches);
    kprintf("4. Sinkronisasi          : %d terkunci, %u lock, %u menunggu\n", mu, lock_total, lock_wait);
    kprintf("5. Deadlock              : %u terdeteksi dan ditangani\n", dl_count);
    kprintf("6. Manajemen memori      : %d/%d blok terpakai\n", bk, NBLK);
    kprintf("7. Sistem berkas         : %d berkas\n", fl);
    kprintf("8. Keamanan              : user %s, gagal login %d\n", is_admin ? "admin" : "tamu", gagal);
    show_threads();
}

static void demo_a(void *a) {
    (void)a;
    for (int i = 1; i <= 3; i++) {
        kprintf("[A] langkah %d/3, status: %s\n", i, state_name[cur->state]);
        thread_sleep(30);
    }
    kprintf("[A] selesai\n");
}
static void demo_b(void *a) {
    (void)a;
    u32 end = cur->cpu_ticks + 40, mid = cur->cpu_ticks + 20;
    int shown = 0;
    kprintf("[B] mulai, status: %s\n", state_name[cur->state]);
    while (cur->cpu_ticks < end) {
        if (!shown && cur->cpu_ticks >= mid) { shown = 1; kprintf("-- Saat B berjalan:\n"); show_threads(); }
        sink++;
    }
    kprintf("[B] selesai\n");
}
static void cmd_threads(void) {
    thread_t *a = thread_create("worker-A", demo_a, NULL, 5);
    thread_t *b = thread_create("worker-B", demo_b, NULL, 40);
    if (!a || !b) { kprintf("Slot thread penuh\n"); return; }
    kprintf("-- NEW:\n"); show_threads();
    thread_start(a); thread_start(b);
    kprintf("-- READY:\n"); show_threads();
    thread_wait(a); thread_wait(b);
    kprintf("-- TERMINATED:\n"); show_threads();
}

static u32 job_burst[3] = { 40, 40, 40 };
static u32 job_fin[3], job_t0;
static void job_fn(void *a) {
    u32 i = (u32)a;
    for (u32 end = cur->cpu_ticks + job_burst[i]; cur->cpu_ticks < end; ) sink++;
}
static u32 angka(const char *s) { u32 n = 0; while (*s >= '0' && *s <= '9') n = n * 10 + (*s++ - '0'); return n; }
static void cmd_sched(char *arg) {
    char *p = arg;
    while (*p && *p != ' ') p++;
    if (*p) *p++ = 0;
    while (*p == ' ') p++;
    if (*arg) {
        if (!strcmp(arg, "srtf")) algo = 1;
        else if (!strcmp(arg, "rr")) {
            algo = 0;
            if (*p) {
                u32 q = angka(p);
                if (q < 1 || q > 100) { kprintf("Quantum harus 1-100 tick\n"); return; }
                quantum = q;
            }
        }
        else { kprintf("Pemakaian: sched [srtf | rr [quantum]]\n"); return; }
    }
    if (algo) kprintf("Algoritma: SRTF\n");
    else kprintf("Algoritma: Round Robin, quantum %u tick (%u ms)\n", quantum, quantum * 10);
    if (!*arg) return;
    const char *nm[3] = { "job-1", "job-2", "job-3" };
    thread_t *t[3];
    job_t0 = ticks;
    for (int i = 0; i < 3; i++) t[i] = thread_create(nm[i], job_fn, (void *)i, job_burst[i]);
    for (int i = 0; i < 3; i++) thread_start(t[i]);
    for (int i = 0; i < 3; i++) thread_wait(t[i]);
    u32 sum = 0;
    for (int i = 0; i < 3; i++) {
        job_fin[i] = t[i]->done_tick - job_t0;
        kprintf("%s burst %u, selesai %u tick\n", nm[i], job_burst[i], job_fin[i]);
        sum += job_fin[i];
    }
    kprintf("Total kerja 3 job = %u tick, rata-rata turnaround: %u tick\n", job_burst[0] + job_burst[1] + job_burst[2], sum / 3);
}

static volatile u32 counter;
static void race_fn(void *a) {
    int safe = (int)a;
    for (int i = 0; i < 5; i++) {
        if (safe) mutex_lock(&mtx[0]);
        u32 tmp = counter;
        yield();
        counter = tmp + 1;
        kprintf("[%s] baca %u, tulis %u\n", cur->name, tmp, tmp + 1);
        if (safe) mutex_unlock(&mtx[0]);
    }
}
static void run_race(int safe) {
    counter = 0;
    thread_t *a = thread_create("racer-1", race_fn, (void *)safe, 0);
    thread_t *b = thread_create("racer-2", race_fn, (void *)safe, 0);
    thread_start(a); thread_start(b);
    thread_wait(a); thread_wait(b);
    kprintf("%s mutex: counter=%u (seharusnya 10)\n", safe ? "Dengan" : "Tanpa", counter);
}
static void cmd_race(void) { run_race(0); run_race(1); }

static void dl_fn(void *a) {
    int k = (int)a;
    mutex_t *p = &mtx[k == 1 ? 2 : 1], *q = &mtx[k == 1 ? 1 : 2];
    mutex_lock(p);
    kprintf("[%s] pegang %s, minta %s\n", cur->name, p->name, q->name);
    thread_sleep(10);
    mutex_lock(q);
    kprintf("[%s] selesai\n", cur->name);
    mutex_unlock(q); mutex_unlock(p);
}
static thread_t *deadlock_find(void) {
    for (int i = 0; i < MAX_THREADS; i++) {
        thread_t *t = &threads[i];
        if (t->state != T_WAITING || !t->wait_obj) continue;
        thread_t *o = ((mutex_t *)t->wait_obj)->owner;
        if (o && o->state == T_WAITING && o->wait_obj && ((mutex_t *)o->wait_obj)->owner == t) return t;
    }
    return NULL;
}
static void kill_thread(thread_t *v) {
    u32 f = irq_save();
    v->state = T_TERMINATED; v->wait_obj = NULL; v->wake_tick = 0;
    for (int i = 0; i < NMTX; i++) if (mtx[i].owner == v) mutex_unlock(&mtx[i]);
    irq_restore(f);
}
static void cmd_deadlock(void) {
    kprintf("-- Skenario: urutan kunci berlawanan\n");
    dl_auto = 0;
    thread_t *x = thread_create("proc-X", dl_fn, (void *)0, 0);
    thread_t *y = thread_create("proc-Y", dl_fn, (void *)1, 0);
    thread_start(x); thread_start(y);
    thread_sleep(50);
    kprintf("Keadaan setelah 50 tick:\n"); show_threads();
    thread_t *d = deadlock_find();
    if (d) {
        mutex_t *wd = d->wait_obj;
        thread_t *o = wd->owner;
        mutex_t *wo = o->wait_obj;
        thread_t *v = d->id > o->id ? d : o;
        kprintf("Deadlock: %s menunggu %s (milik %s), %s menunggu %s (milik %s)\n",
                d->name, wd->name, o->name, o->name, wo->name, d->name);
        kprintf("Penanganan: hentikan %s dan lepas kuncinya\n", v->name);
        kill_thread(v);
        dl_count++;
    }
    dl_auto = 1;
    thread_wait(x); thread_wait(y);
    kprintf("-- Pencegahan: urutan kunci sama\n");
    x = thread_create("proc-X", dl_fn, (void *)0, 0);
    y = thread_create("proc-Y", dl_fn, (void *)2, 0);
    thread_start(x); thread_start(y);
    thread_wait(x); thread_wait(y);
}

static void mem_map(void) {
    int n = 0;
    kprintf("[");
    for (int i = 0; i < NBLK; i++) { kprintf("%c", used[i] ? '#' : '.'); n += used[i]; }
    kprintf("] terpakai %d B, tersedia %d B (%d/%d blok)\n", n * BLK, (NBLK - n) * BLK, n, NBLK);
}
static void cmd_mem(void) {
    mem_map();
    void *a = blk_alloc(), *b = blk_alloc();
    if (!a || !b) { kprintf("Memori penuh\n"); blk_free(a); blk_free(b); return; }
    kprintf("alloc A=0x%x B=0x%x\n", (u32)a, (u32)b); mem_map();
    blk_free(a);
    kprintf("free A\n"); mem_map();
    kprintf("free A lagi: %s\n", blk_free(a) ? "ditolak" : "ok");
    blk_free(b);
    kprintf("free B\n"); mem_map();
    kprintf("-- Uji Out of Memory\n");
    void *p[NBLK]; int k = 0;
    while (k < NBLK && (p[k] = blk_alloc())) k++;
    kprintf("alloc %d blok sampai habis\n", k); mem_map();
    void *z = blk_alloc();
    kprintf("alloc lagi: %s\n", z ? "berhasil" : "ditolak (Out of Memory), kernel tetap jalan");
    if (z) blk_free(z);
    for (int i = 0; i < k; i++) blk_free(p[i]);
    kprintf("semua dilepas\n"); mem_map();
}

static void cmd_ls(void) {
    kprintf("NAMA            UKURAN\n");
    for (int i = 0; i < MAX_FILES; i++)
        if (files[i].data) { pad(files[i].name, 16); kprintf("%u B\n", files[i].size); }
}
static void cmd_cat(const char *n) {
    file_t *f = fs_find(n);
    if (!f) { kprintf("Berkas tidak ada\n"); return; }
    kprintf("%s", f->data);
    if (f->size && f->data[f->size - 1] != '\n') kprintf("\n");
}
static void cmd_tulis(char *arg) {
    if (need_admin()) return;
    char *txt = arg;
    while (*txt && *txt != ' ') txt++;
    if (*txt) *txt++ = 0;
    while (*txt == ' ') txt++;
    for (char *c = txt; *c; c++) if (*c == ';') *c = '\n';
    if (!*arg) { kprintf("Pemakaian: tulis <berkas> <teks>\n"); return; }
    int baru = !fs_find(arg);
    int r = fs_write(arg, txt);
    if (r == 0) kprintf(baru ? "OK: berkas dibuat\n" : "OK: berkas diperbarui\n");
    else kprintf(r == -1 ? "Tabel berkas penuh\n" : "Memori penuh\n");
}
static void cmd_hapus(const char *n) {
    if (need_admin()) return;
    file_t *f = fs_find(n);
    if (!f) { kprintf("Berkas tidak ada\n"); return; }
    mutex_lock(&mtx[3]);
    blk_free(f->data); f->data = NULL; f->size = 0;
    mutex_unlock(&mtx[3]);
    kprintf("OK\n");
}
typedef struct { char id[8]; char judul[40]; char rak[8]; } buku_t;
#define MAX_BUKU 8
static buku_t buku[MAX_BUKU];

static int katalog_muat(void) {
    file_t *f = fs_find("katalog.txt");
    int n = 0;
    if (!f) return 0;
    const char *p = f->data;
    while (*p && n < MAX_BUKU) {
        char ln[80]; u32 k = 0;
        while (*p && *p != '\n') { if (k < sizeof(ln) - 1) ln[k++] = *p; p++; }
        if (*p == '\n') p++;
        ln[k] = 0;
        char *jd = NULL, *rk = NULL;
        for (char *c = ln; *c; c++)
            if (*c == '|') { *c = 0; if (!jd) jd = c + 1; else if (!rk) rk = c + 1; }
        if (!jd || !rk) continue;
        strcopy(buku[n].id, ln, sizeof(buku[n].id));
        strcopy(buku[n].judul, jd, sizeof(buku[n].judul));
        strcopy(buku[n].rak, rk, sizeof(buku[n].rak));
        n++;
    }
    return n;
}
static u32 tambah_str(char *o, u32 len, const char *s) { while (*s) o[len++] = *s++; return len; }
static int katalog_simpan(int n) {
    char out[BLK]; u32 len = 0;
    for (int i = 0; i < n; i++) {
        if (len + strlen(buku[i].id) + strlen(buku[i].judul) + strlen(buku[i].rak) + 3 >= BLK) return -1;
        len = tambah_str(out, len, buku[i].id);    out[len++] = '|';
        len = tambah_str(out, len, buku[i].judul); out[len++] = '|';
        len = tambah_str(out, len, buku[i].rak);   out[len++] = '\n';
    }
    out[len] = 0;
    return fs_write("katalog.txt", out);
}
static int sama(const char *a, const char *b) {
    while (*a && *b && lower(*a) == lower(*b)) { a++; b++; }
    return !*a && !*b;
}
static int cari_id(int n, const char *id) {
    for (int i = 0; i < n; i++) if (sama(buku[i].id, id)) return i;
    return -1;
}
static int ada_pipa(const char *s) { for (; *s; s++) if (*s == '|') return 1; return 0; }

static void cmd_cari(const char *kata) {
    if (!*kata) { kprintf("Pemakaian: cari <judul>\n"); return; }
    if (!fs_find("katalog.txt")) { kprintf("katalog.txt tidak ada\n"); return; }
    int n = katalog_muat(), ketemu = 0;
    for (int i = 0; i < n; i++)
        if (mengandung(buku[i].judul, kata)) { kprintf("ID: %s  Rak: %s\n", buku[i].id, buku[i].rak); ketemu++; }
    if (!ketemu) kprintf("Buku tidak ditemukan\n");
}
static void cmd_tambah(char *arg) {
    if (need_admin()) return;
    char *id = arg, *jd = NULL, *rk = NULL;
    for (char *c = arg; *c; c++)
        if (*c == '|') { *c = 0; if (!jd) jd = c + 1; else if (!rk) rk = c + 1; }
    if (!*id || !jd || !*jd || !rk || !*rk) { kprintf("Pemakaian: tambah <id>|<judul>|<rak>\n"); return; }
    int n = katalog_muat();
    if (cari_id(n, id) >= 0) { kprintf("ID %s sudah ada\n", id); return; }
    if (n >= MAX_BUKU) { kprintf("Katalog penuh (maks %d buku)\n", MAX_BUKU); return; }
    strcopy(buku[n].id, id, sizeof(buku[n].id));
    strcopy(buku[n].judul, jd, sizeof(buku[n].judul));
    strcopy(buku[n].rak, rk, sizeof(buku[n].rak));
    kprintf(katalog_simpan(n + 1) == 0 ? "OK: %s ditambahkan\n" : "Gagal menyimpan (%s)\n", buku[n].id);
}
static void cmd_ubah(char *arg) {
    if (need_admin()) return;
    char *f = arg, *v;
    while (*f && *f != ' ') f++;
    if (*f) *f++ = 0;
    while (*f == ' ') f++;
    v = f;
    while (*v && *v != ' ') v++;
    if (*v) *v++ = 0;
    while (*v == ' ') v++;
    if (!*arg || !*f || !*v || ada_pipa(v)) { kprintf("Pemakaian: ubah <id> judul|rak <isi baru>\n"); return; }
    int n = katalog_muat(), i = cari_id(n, arg);
    if (i < 0) { kprintf("ID %s tidak ada\n", arg); return; }
    if (!strcmp(f, "judul")) strcopy(buku[i].judul, v, sizeof(buku[i].judul));
    else if (!strcmp(f, "rak")) strcopy(buku[i].rak, v, sizeof(buku[i].rak));
    else { kprintf("Yang bisa diubah: judul atau rak\n"); return; }
    if (katalog_simpan(n) != 0) { kprintf("Gagal menyimpan\n"); return; }
    kprintf("OK: %s | %s | %s\n", buku[i].id, buku[i].judul, buku[i].rak);
}
static void cmd_hapusbuku(const char *id) {
    if (need_admin()) return;
    int n = katalog_muat(), i = cari_id(n, id);
    if (i < 0) { kprintf("ID %s tidak ada\n", id); return; }
    for (; i < n - 1; i++) buku[i] = buku[i + 1];
    kprintf(katalog_simpan(n - 1) == 0 ? "OK: buku dihapus\n" : "Gagal menyimpan\n");
}
static void cmd_login(const char *pw) {
    if (is_admin) { kprintf("Sudah login\n"); return; }
    if (gagal >= 3) { kprintf("Login dikunci\n"); return; }
    if (!strcmp(pw, "admin123")) { is_admin = 1; gagal = 0; kprintf("Login admin berhasil\n"); }
    else { gagal++; kprintf("Password salah (%d/3)\n", gagal); }
}

static void baris(const char *c, const char *d) { kprintf("  "); pad(c, 28); kprintf("%s\n", d); }
static void judul(const char *t) { kprintf("\n%s\n", t); }
static void help(void) {
    kprintf("==================== DAFTAR PERINTAH ====================\n");
    judul("[Perpustakaan - CRUD buku]");
    baris("cari <judul>", "Cari buku, tampil id dan rak");
    baris("tambah <id>|<judul>|<rak>", "Tambah buku (admin)");
    baris("ubah <id> judul|rak <isi>", "Ubah judul atau rak (admin)");
    baris("hapusbuku <id>", "Hapus buku (admin)");
    judul("[1] Booting dan CLI");
    baris("help", "Tampilkan daftar perintah");
    baris("clear", "Bersihkan layar");
    baris("reboot", "Mulai ulang OS");
    judul("[2] Proses dan Thread");
    baris("ps", "Status 8 bagian OS + daftar thread");
    baris("threads", "Demo status thread");
    judul("[3] Penjadwalan CPU");
    baris("sched", "Lihat algoritma aktif");
    baris("sched srtf", "Demo SRTF");
    baris("sched rr [quantum]", "Demo Round Robin (quantum 1-100 tick)");
    judul("[4] Sinkronisasi dan Race Condition");
    baris("race", "Demo tanpa dan dengan mutex");
    judul("[5] Deadlock");
    baris("deadlock", "Demo deadlock, penanganan, pencegahan");
    judul("[6] Manajemen Memori");
    baris("mem", "Demo alokasi dan pembebasan blok");
    judul("[7] Sistem Berkas");
    baris("ls", "Daftar berkas");
    baris("cat <berkas>", "Tampilkan isi berkas");
    baris("tulis <berkas> <teks>", "Tulis berkas (admin)");
    baris("hapus <berkas>", "Hapus berkas (admin)");
    judul("[8] Keamanan dan Proteksi Akses");
    baris("login <sandi>", "Masuk sebagai admin");
    baris("logout", "Keluar dari admin");
    baris("whoami", "Tampilkan user aktif");
    kprintf("\n=========================================================\n");
}
static void exec(char *cmd) {
    char *arg = cmd;
    while (*arg && *arg != ' ') arg++;
    char *sp = arg;
    if (*arg) *arg++ = 0;
    while (*arg == ' ') arg++;
    if (!*cmd) return;
    if      (!strcmp(cmd, "help"))     help();
    else if (!strcmp(cmd, "clear"))    kprintf("\x1b[2J\x1b[H");
    else if (!strcmp(cmd, "reboot"))   outb(0x64, 0xFE);
    else if (!strcmp(cmd, "cari"))     cmd_cari(arg);
    else if (!strcmp(cmd, "tambah"))   cmd_tambah(arg);
    else if (!strcmp(cmd, "ubah"))     cmd_ubah(arg);
    else if (!strcmp(cmd, "hapusbuku")) cmd_hapusbuku(arg);
    else if (!strcmp(cmd, "ps"))       cmd_ps();
    else if (!strcmp(cmd, "threads"))  cmd_threads();
    else if (!strcmp(cmd, "sched"))    cmd_sched(arg);
    else if (!strcmp(cmd, "race"))     cmd_race();
    else if (!strcmp(cmd, "deadlock")) cmd_deadlock();
    else if (!strcmp(cmd, "mem"))      cmd_mem();
    else if (!strcmp(cmd, "ls"))       cmd_ls();
    else if (!strcmp(cmd, "cat"))      cmd_cat(arg);
    else if (!strcmp(cmd, "tulis"))    cmd_tulis(arg);
    else if (!strcmp(cmd, "hapus"))    cmd_hapus(arg);
    else if (!strcmp(cmd, "login"))    cmd_login(arg);
    else if (!strcmp(cmd, "logout"))   { is_admin = 0; kprintf("Logout\n"); }
    else if (!strcmp(cmd, "whoami"))   kprintf("%s\n", is_admin ? "admin" : "tamu");
    else { if (arg > sp) *sp = ' '; cmd_cari(cmd); }
}
static void shell(void) {
    char line[160]; int len;
    for (;;) {
        kprintf("pustakaos[%s]> ", is_admin ? "admin" : "tamu");
        len = 0;
        for (;;) {
            if (!serial_has_char()) { thread_sleep(1); continue; }
            char c = serial_getc();
            if (c == '\r' || c == '\n') { kprintf("\n"); break; }
            if ((c == 0x7f || c == 8) && len > 0) { len--; kprintf("\b \b"); continue; }
            if (c >= 32 && c < 127 && len < (int)sizeof(line) - 1) { line[len++] = c; putc_raw(c); }
        }
        line[len] = 0;
        char *p = line; while (*p == ' ') p++;
        char *e = p + strlen(p); while (e > p && e[-1] == ' ') *--e = 0;
        exec(p);
    }
}

void kmain(u32 magic, u32 *info) {
    serial_init();
    kprintf("\n");
    kprintf(" ____            _        _          ___  ____\n");
    kprintf("|  _ \\ _   _ ___| |_ __ _| | ____ _ / _ \\/ ___|\n");
    kprintf("| |_) | | | / __| __/ _` | |/ / _` | | | \\___ \\\n");
    kprintf("|  __/| |_| \\__ \\ || (_| |   < (_| | |_| |___) |\n");
    kprintf("|_|    \\__,_|___/\\__\\__,_|_|\\_\\__,_|\\___/|____/\n");
    kprintf("\n  PustakaOS v1.0 - Sistem Perpustakaan\n\n");
    kprintf("[BOOT] Multiboot %s\n", magic == 0x2BADB002 ? "OK" : "TIDAK VALID");
    if (info[0] & 1) kprintf("[BOOT] Memori %u KB + %u KB\n", info[1], info[2]);
    gdt_init(); kprintf("[BOOT] GDT OK\n");
    idt_init(); kprintf("[BOOT] IDT OK\n");
    threads_init(); kprintf("[BOOT] Thread OK\n");
    fs_init(); kprintf("[BOOT] Sistem berkas OK\n");
    pic_pit_init(); kprintf("[BOOT] Timer 100 Hz OK\n");
    kprintf("Ketik 'help'\n\n");
    __asm__ volatile("sti");
    shell();
}
