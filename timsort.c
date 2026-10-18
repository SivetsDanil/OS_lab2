#include "timsort.h"

#define MIN_MERGE 32

typedef struct {
    long base;
    long len;
} run_t;

static long min_run(long n) {
    long r = 0;
    while (n >= MIN_MERGE) {
        r |= n & 1;
        n >>= 1;
    }
    return n + r;
}

static long count_run(int* a, long lo, long hi) {
    long r = lo + 1;
    if (r == hi) return 1;
    if (a[r++] < a[lo]) {
        while (r < hi && a[r] < a[r - 1]) r++;
        for (long i = lo, j = r - 1; i < j; i++, j--) {
            int x = a[i];
            a[i] = a[j];
            a[j] = x;
        }
    } else {
        while (r < hi && a[r] >= a[r - 1]) r++;
    }
    return r - lo;
}

static void insertion_sort(int* a, long lo, long hi, long st) {
    for (long i = st; i < hi; i++) {
        int x = a[i];
        long l = lo, r = i;
        while (l < r) {
            long m = (l + r) / 2;
            if (x < a[m]) r = m; else l = m + 1;
        }
        for (long j = i; j > l; j--) a[j] = a[j - 1];
        a[l] = x;
    }
}

static void merge(int* a, int* tmp, long lo, long mid, long hi) {
    long n1 = mid - lo;
    for (long i = 0; i < n1; i++) tmp[i] = a[lo + i];
    long i = 0, j = mid, k = lo;
    while (i < n1 && j < hi) a[k++] = tmp[i] <= a[j] ? tmp[i++] : a[j++];
    while (i < n1) a[k++] = tmp[i++];
}

static void merge_at(int* a, int* tmp, run_t* st, int* sz, int i) {
    merge(a, tmp, st[i].base, st[i + 1].base, st[i + 1].base + st[i + 1].len);
    st[i].len += st[i + 1].len;
    for (int k = i + 1; k < *sz - 1; k++) st[k] = st[k + 1];
    (*sz)--;
}

void timsort(int* a, long n, int* tmp) {
    run_t st[85];
    int sz = 0;
    long mr = min_run(n), lo = 0;
    while (lo < n) {
        long len = count_run(a, lo, n);
        if (len < mr) {
            long end = lo + mr < n ? lo + mr : n;
            insertion_sort(a, lo, end, lo + len);
            len = end - lo;
        }
        st[sz].base = lo;
        st[sz].len = len;
        sz++;
        lo += len;
        while (sz > 1) {
            int k = sz - 2;
            if ((k > 0 && st[k - 1].len <= st[k].len + st[k + 1].len) || (k > 1 && st[k - 2].len <= st[k - 1].len + st[k].len)) {
                if (st[k - 1].len < st[k + 1].len) k--;
            } else if (st[k].len > st[k + 1].len) {
                break;
            }
            merge_at(a, tmp, st, &sz, k);
        }
    }
    while (sz > 1) {
        int k = sz - 2;
        if (k > 0 && st[k - 1].len < st[k + 1].len) k--;
        merge_at(a, tmp, st, &sz, k);
    }
}
