#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>
#include <sys/resource.h>

// task info for each thread
typedef struct {
    int *arr;
    int start;
    int len;
} task_t;

static int g_max_value; // shared global max
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER; // lock for updating it

// each thread finds a local max in its part
static void* worker(void* arg) {
    task_t *t = (task_t*)arg;
    int local = t->arr[t->start];
    for (int i = 1; i < t->len; i++) {
        int v = t->arr[t->start + i];
        if (v > local) local = v;
    }
    // safely update the shared max
    pthread_mutex_lock(&g_lock);
    if (local > g_max_value) g_max_value = local;
    pthread_mutex_unlock(&g_lock);
    return NULL;
}

// fill array with random values
static void fill(int *a, int n) {
    srand(42);
    for (int i = 0; i < n; i++) a[i] = rand();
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

    // set up thread data
    task_t *tasks = (task_t*)malloc(workers * sizeof(task_t));
    pthread_t *th = (pthread_t*)malloc(workers * sizeof(pthread_t));

    int off = 0;
    for (int i = 0; i < workers; i++) {
        int len = N / workers + (i < (N % workers));
        tasks[i] = (task_t){a, off, len};
        off += len;
    }

    g_max_value = a[0]; // start with first value
    double t0 = now_sec();

    // start all threads
    for (int i = 0; i < workers; i++)
        pthread_create(&th[i], NULL, worker, &tasks[i]);
    // wait for all to finish
    for (int i = 0; i < workers; i++)
        pthread_join(th[i], NULL);

    double t1 = now_sec();

    // print result
    printf("[thread_max] N=%d workers=%d time=%.6f s max=%d RSS≈%ld KB\n",
           N, workers, (t1 - t0), g_max_value, rss_kb());

    free(a);
    free(tasks);
    free(th);
}

int main(void) {
    int sizes[2] = {32, 131072};
    int wset[4] = {1, 2, 4, 8};
    // test different sizes and worker counts
    for (int si = 0; si < 2; ++si)
        for (int wi = 0; wi < 4; ++wi)
            run_case(sizes[si], wset[wi]);
    return 0;
}
