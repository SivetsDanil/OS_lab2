#include <unistd.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include "timsort.h"

#define USAGE "usage: lab2 -t threads -n size [-w seconds]\n"

typedef struct {
    int* a;
    int* tmp;
    long n;
    int t;
    int wait;
    pthread_barrier_t bar;
} job_t;

typedef struct {
    job_t* j;
    int id;
} arg_t;

static void put(int fd, const char* s, long len) {
    if (write(fd, s, len) != len) _exit(1);
}

static void put_str(const char* s) {
    long len = 0;
    while (s[len]) len++;
    put(1, s, len);
}

static void put_err(const char* s) {
    long len = 0;
    while (s[len]) len++;
    put(2, s, len);
}

static void put_num(long x) {
    char buf[24], tmp[24];
    int len = 0, t = 0;
    if (x < 0) { buf[len++] = '-'; x = -x; }
    if (x == 0) tmp[t++] = '0';
    while (x > 0) { tmp[t++] = (char)('0' + x % 10); x /= 10; }
    while (t > 0) buf[len++] = tmp[--t];
    put(1, buf, len);
}

static void put_double(double x) {
    long v = (long)(x * 1000 + 0.5);
    char buf[5] = { '.', (char)('0' + v / 100 % 10), (char)('0' + v / 10 % 10), (char)('0' + v % 10), '\0' };
    put_num(v / 1000);
    put_str(buf);
}

static void put_array(const char* name, const int* a, long n) {
    put_str(name);
    for (long i = 0; i < n; i++) {
        put_str(" ");
        put_num(a[i]);
    }
    put_str("\n");
}

static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
}

static long bnd(const job_t* j, long i) {
    if (i > j->t) i = j->t;
    return i * j->n / j->t;
}

static long co_rank(long k, const int* a, long la, const int* b, long lb) {
    long lo = k > lb ? k - lb : 0, hi = k < la ? k : la;
    while (lo < hi) {
        long i = (lo + hi) / 2;
        if (a[i] <= b[k - i - 1]) lo = i + 1; else hi = i;
    }
    return lo;
}

static void merge_part(const int* a, long la, const int* b, long lb, int* out, long from, long to) {
    long i = co_rank(from, a, la, b, lb), j = from - i;
    long ie = co_rank(to, a, la, b, lb), je = to - ie;
    for (long k = from; k < to; k++) {
        if (j >= je || (i < ie && a[i] <= b[j])) out[k] = a[i++];
        else out[k] = b[j++];
    }
}

static void* worker(void* p) {
    arg_t* w = p;
    job_t* j = w->j;
    long lo = bnd(j, w->id), hi = bnd(j, w->id + 1);
    timsort(j->a + lo, hi - lo, j->tmp + lo);
    if (j->wait > 0) {
        pthread_barrier_wait(&j->bar);
        if (w->id == 0) sleep(j->wait);
        pthread_barrier_wait(&j->bar);
    }
    int* src = j->a;
    int* dst = j->tmp;
    for (long k = 1; k < j->t; k *= 2) {
        pthread_barrier_wait(&j->bar);
        long g = w->id / (2 * k) * (2 * k);
        long l = bnd(j, g), m = bnd(j, g + k), r = bnd(j, g + 2 * k);
        merge_part(src + l, m - l, src + m, r - m, dst + l, lo - l, hi - l);
        int* x = src;
        src = dst;
        dst = x;
    }
    if (src != j->a) {
        pthread_barrier_wait(&j->bar);
        for (long i = lo; i < hi; i++) j->a[i] = src[i];
    }
    return NULL;
}

static int par_sort(int* a, long n, int* tmp, int t, int wait) {
    job_t j;
    j.a = a;
    j.tmp = tmp;
    j.n = n;
    j.t = t;
    j.wait = wait;
    pthread_t* th = malloc(t * sizeof(pthread_t));
    arg_t* args = malloc(t * sizeof(arg_t));
    if (!th || !args || pthread_barrier_init(&j.bar, NULL, t) != 0) {
        free(th);
        free(args);
        return -1;
    }
    for (int i = 0; i < t; i++) {
        args[i].j = &j;
        args[i].id = i;
    }
    for (int i = 1; i < t; i++) {
        if (pthread_create(&th[i], NULL, worker, &args[i]) != 0) {
            put_err("lab2: pthread_create failed\n");
            exit(1);
        }
    }
    worker(&args[0]);
    for (int i = 1; i < t; i++) pthread_join(th[i], NULL);
    pthread_barrier_destroy(&j.bar);
    free(th);
    free(args);
    return 0;
}

int main(int argc, char* argv[]) {
    long t = 0, n = 0, wait = 0;
    int c;
    while ((c = getopt(argc, argv, "t:n:w:")) != -1) {
        if (c == 't') t = atol(optarg);
        else if (c == 'n') n = atol(optarg);
        else if (c == 'w') wait = atol(optarg);
        else {
            put_err(USAGE);
            return 1;
        }
    }
    if (t < 1 || t > 100000 || n < 1 || wait < 0) {
        put_err(USAGE);
        return 1;
    }
    int* s = malloc(n * sizeof(int));
    int* p = malloc(n * sizeof(int));
    int* tmp = malloc(n * sizeof(int));
    if (!s || !p || !tmp) {
        put_err("lab2: out of memory\n");
        return 1;
    }
    srand(time(NULL));
    for (long i = 0; i < n; i++) s[i] = p[i] = rand() % 1000000;
    put_str("pid: "); put_num(getpid()); put_str("\n");
    put_str("threads: "); put_num(t); put_str("\n");
    put_str("size: "); put_num(n); put_str("\n");
    if (n <= 20) put_array("array:", s, n);
    double t0 = now_ms();
    timsort(s, n, tmp);
    double t1 = now_ms();
    if (par_sort(p, n, tmp, t, wait) != 0) {
        put_err("lab2: parallel sort failed\n");
        return 1;
    }
    double t2 = now_ms();
    int ok = 1;
    for (long i = 0; i < n; i++) {
        if (s[i] != p[i] || (i > 0 && p[i - 1] > p[i])) ok = 0;
    }
    if (n <= 20) put_array("sorted:", p, n);
    double seq = t1 - t0, par = t2 - t1;
    put_str("sequential: "); put_double(seq); put_str(" ms\n");
    put_str("parallel: "); put_double(par); put_str(" ms\n");
    put_str("speedup: "); put_double(seq / par); put_str("\n");
    put_str("efficiency: "); put_double(seq / par / t); put_str("\n");
    put_str(ok ? "check: ok\n" : "check: fail\n");
    free(s);
    free(p);
    free(tmp);
    return ok ? 0 : 1;
}
