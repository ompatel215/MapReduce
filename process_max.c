#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
#include <semaphore.h>

// shared memory structure with a lock and one value
typedef struct {
    sem_t lock;   // semaphore for locking
    int value;    // shared integer for global max
} shm_buf_t;

// fill array with random numbers
static void fill(int *a, int n) {
    srand(42);
    for (int i=0; i<n; i++) a[i] = rand();
}

// get current time in seconds
static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void run_case(int N, int workers) {
    if (workers < 1) workers = 1;
    if (workers > N) workers = N;

    // make shared memory for the array
    int shmid_arr = shmget(IPC_PRIVATE, N * sizeof(int), IPC_CREAT | 0600);
    int *arr = (int*)shmat(shmid_arr, NULL, 0);
    fill(arr, N);

    // make shared memory for the one int and lock
    int shmid_buf = shmget(IPC_PRIVATE, sizeof(shm_buf_t), IPC_CREAT | 0600);
    shm_buf_t *buf = (shm_buf_t*)shmat(shmid_buf, NULL, 0);

    // initialize lock and set starting max
    sem_init(&buf->lock, 1, 1);
    buf->value = arr[0];

    // split work between processes
    int *lens = (int*)malloc(workers * sizeof(int));
    int off = 0;
    for (int i=0; i<workers; i++)
        lens[i] = N/workers + (i < (N % workers));

    double t0 = now_sec();
    off = 0;

    // create worker processes
    for (int i=0; i<workers; i++) {
        int start = off, len = lens[i];
        pid_t pid = fork();
        if (pid == 0) { // child process
            // find local max
            int local = arr[start];
            for (int j=1; j<len; j++) {
                int v = arr[start + j];
                if (v > local) local = v;
            }
            // update shared max safely
            sem_wait(&buf->lock);
            if (local > buf->value) buf->value = local;
            sem_post(&buf->lock);
            _exit(0);
        }
        off += len;
    }

    // wait for all children to finish
    for (int i=0; i<workers; i++) wait(NULL);
    double t1 = now_sec();

    // print result
    printf("[process_max] N=%d workers=%d time=%.6f s max=%d\n",
           N, workers, (t1 - t0), buf->value);

    // cleanup shared memory and lock
    sem_destroy(&buf->lock);
    shmdt(arr);
    shmdt(buf);
    shmctl(shmid_arr, IPC_RMID, NULL);
    shmctl(shmid_buf, IPC_RMID, NULL);
    free(lens);
}

int main(void) {
    int sizes[2] = {32, 131072};
    int wset[4] = {1, 2, 4, 8};
    // run all test cases
    for (int si=0; si<2; ++si)
        for (int wi=0; wi<4; ++wi)
            run_case(sizes[si], wset[wi]);
    return 0;
}
