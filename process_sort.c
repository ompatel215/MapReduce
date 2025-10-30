#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <sys/resource.h>

// compare two ints for qsort
static int cmp_int(const void *a, const void *b) {
    int x = *(const int*)a, y = *(const int*)b;
    return (x > y) - (x < y);
}

// fill array with random numbers
static void fill(int *a, int n) {
    srand(42);
    for (int i = 0; i < n; i++) a[i] = rand();
}

// check if array is sorted
static int is_sorted(int *a, int n) {
    for (int i = 1; i < n; i++)
        if (a[i] < a[i - 1]) return 0;
    return 1;
}

// merge two sorted parts together
static void merge_two(int *A, int as, int an, int *B, int bs, int bn, int *out) {
    int i = as, j = bs, k = 0;
    while (i < as + an && j < bs + bn)
        out[k++] = (A[i] <= B[j]) ? A[i++] : B[j++];
    while (i < as + an) out[k++] = A[i++];
    while (j < bs + bn) out[k++] = B[j++];
    for (int t = 0; t < k; t++) A[as + t] = out[t];
}

// merge all sorted chunks in order
static void kway_merge(int *a, int n, int k, int *lens) {
    int *tmp = (int*)malloc(n * sizeof(int));
    for (int r = 1; r < k; ++r) {
        int left_len = 0;
        for (int i = 0; i < r; i++) left_len += lens[i];
        merge_two(a, 0, left_len, a, left_len, lens[r], tmp);
    }
    free(tmp);
}

// get current time in seconds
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
    if (workers < 1) workers = 1;
    if (workers > N) workers = N;

    // make shared memory for the array
    int shmid = shmget(IPC_PRIVATE, N * sizeof(int), IPC_CREAT | 0600);
    int *a = (int*)shmat(shmid, NULL, 0);
    fill(a, N);

    // split array into equal chunks
    int *lens = (int*)malloc(workers * sizeof(int));
    int off = 0;
    for (int i = 0; i < workers; i++)
        lens[i] = N / workers + (i < (N % workers));

    double t0 = now_sec();

    // create processes, each sorts its chunk
    off = 0;
    for (int i = 0; i < workers; i++) {
        int start = off, len = lens[i];
        pid_t pid = fork();
        if (pid == 0) { // child
            qsort(a + start, len, sizeof(int), cmp_int);
            _exit(0);
        }
        off += len;
    }

    // parent waits for all children
    for (int i = 0; i < workers; i++) wait(NULL);

    // merge sorted chunks
    kway_merge(a, N, workers, lens);
    double t1 = now_sec();

    // print timing and check
    printf("[process_sort] N=%d workers=%d time=%.6f s sorted=%s RSS≈%ld KB\n",
           N, workers, (t1 - t0), is_sorted(a, N) ? "yes" : "no", rss_kb());

    // cleanup
    shmdt(a);
    shmctl(shmid, IPC_RMID, NULL);
    free(lens);
}

int main(void) {
    int sizes[2] = {32, 131072};
    int wset[4] = {1, 2, 4, 8};
    // run tests for each size and worker count
    for (int si = 0; si < 2; ++si)
        for (int wi = 0; wi < 4; ++wi)
            run_case(sizes[si], wset[wi]);
    return 0;
}
