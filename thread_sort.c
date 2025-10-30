#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <string.h>
#include <sys/resource.h>

// info for each thread
typedef struct {
    int *arr;   // whole array
    int start;  // start index
    int len;    // how many numbers to sort
} task_t;

// compare function for qsort
static int cmp_int(const void *a, const void *b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

// each thread sorts its own chunk
void* worker_sort(void* arg) {
    task_t *t = (task_t*)arg;
    qsort(t->arr + t->start, t->len, sizeof(int), cmp_int);
    return NULL;
}

// merge two sorted parts
static void merge_two(int *A, int as, int an, int *B, int bs, int bn, int *out) {
    int i = as, j = bs, k = 0;
    while (i < as + an && j < bs + bn)
        out[k++] = (A[i] <= B[j]) ? A[i++] : B[j++];
    while (i < as + an) out[k++] = A[i++];
    while (j < bs + bn) out[k++] = B[j++];
    for (int t = 0; t < k; ++t) A[as + t] = out[t];
}

// merge all sorted chunks one by one
static void kway_merge(int *a, int n, int k, int *lens) {
    int *tmp = (int*)malloc(n * sizeof(int));
    int runs = k;
    for (int r = 1; r < runs; ++r) {
        int left_len = 0;
        for (int i = 0; i < r; ++i) left_len += lens[i];
        int right_start = left_len;
        int right_len = lens[r];
        merge_two(a, 0, left_len, a, right_start, right_len, tmp);
    }
    free(tmp);
}

// fill array with random numbers
static void fill(int *a, int n) {
    srand(42);
    for (int i = 0; i < n; ++i) a[i] = rand();
}

// check if array is sorted
static int is_sorted(int *a, int n) {
    for (int i = 1; i < n; ++i)
        if (a[i] < a[i - 1]) return 0;
    return 1;
}

// get current time
static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

// get memory usage (works on mac/linux)
static long rss_kb(void) {
    struct rusage ru;
    getrusage(RUSAGE_SELF, &ru);
#ifdef __APPLE__
    return ru.ru_maxrss / 1024;
#else
    return ru.ru_maxrss;
#endif
}

static void run_case(int N, int workers) {
    int *a = (int*)malloc(N * sizeof(int));
    fill(a, N);

    if (workers < 1) workers = 1;
    if (workers > N) workers = N;

    // make chunk sizes
    int *lens = (int*)malloc(workers * sizeof(int));
    for (int i = 0; i < workers; i++)
        lens[i] = N / workers + (i < (N % workers));

    // create threads
    pthread_t *th = (pthread_t*)malloc(workers * sizeof(pthread_t));
    task_t *tasks = (task_t*)malloc(workers * sizeof(task_t));

    int off = 0;
    for (int i = 0; i < workers; i++) {
        tasks[i].arr = a;
        tasks[i].start = off;
        tasks[i].len = lens[i];
        off += lens[i];
    }

    // start timing and run threads
    double t0 = now_sec();
    for (int i = 0; i < workers; i++)
        pthread_create(&th[i], NULL, worker_sort, &tasks[i]);
    for (int i = 0; i < workers; i++)
        pthread_join(th[i], NULL);

    // merge results
    kway_merge(a, N, workers, lens);
    double t1 = now_sec();

    // print timing and result
    printf("[thread_sort] N=%d workers=%d time=%.6f s sorted=%s RSS≈%ld KB\n",
           N, workers, (t1 - t0), is_sorted(a, N) ? "yes" : "no", rss_kb());

    free(a);
    free(lens);
    free(th);
    free(tasks);
}

int main(void) {
    int sizes[2] = {32, 131072};
    int wset[4] = {1, 2, 4, 8};
    // test for both input sizes and thread counts
    for (int si = 0; si < 2; ++si)
        for (int wi = 0; wi < 4; ++wi)
            run_case(sizes[si], wset[wi]);
    return 0;
}
