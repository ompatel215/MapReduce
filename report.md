# Project Report  
**MapReduce Systems for Parallel Sorting and Max-Value Aggregation**

**Name:** Om Patel  
**Course:** CMPSC 472 – Operating Systems  
**Professor:** Janghoon Yang  
**Date:** 10/29/2025  

---

## 1. Project Description

This project simulates a small MapReduce-style system on a single machine using threads and processes.  
It focuses on the operating system concepts of parallelism, inter-process communication (IPC), and synchronization.  

The goal is to split work among multiple workers, process data in parallel, and then merge or aggregate results, similar to how MapReduce operates on distributed systems.

### Overview of the Two MapReduce-Style Tasks

#### Part 1: Parallel Sorting
- The program generates an array of random integers.  
- The array is divided into chunks depending on the number of workers (1, 2, 4, or 8).  
- Each worker sorts its assigned chunk independently using qsort (Map phase).  
- After all workers finish, the main thread merges the sorted chunks into one final sorted array (Reduce phase).

#### Part 2: Max-Value Aggregation
- Each worker scans its chunk to find the local maximum.  
- All workers update a shared integer that holds the global maximum.  
- Threads use a mutex lock, and processes use a semaphore to prevent race conditions.  
- After synchronization, the final maximum value is printed.

### Why Multithreading, Multiprocessing, and Synchronization Are Considered

- Multithreading allows concurrent sorting or max-finding within one process, sharing memory easily and efficiently.  
- Multiprocessing provides process isolation and demonstrates how workers communicate using IPC (System V shared memory).  
- Synchronization ensures only one worker updates shared data at a time, preventing race conditions and inconsistent results.

---

## 2. Instructions

### How to Build
```bash
make

```

### How to Run
```bash
./thread_sort
./process_sort
./thread_max
./process_max
```

Each program tests two input sizes (32 and 131,072) and runs with 1, 2, 4, and 8 workers.  

**Example Output:**
```
[thread_sort] N=131072 workers=4 time=0.012 s sorted=yes
[process_max] N=131072 workers=8 time=0.004 s max=2147482001
```

You can adjust array sizes or worker counts in the source code to test additional scenarios.

---

## 3. Structure of the Code

Each program follows a MapReduce-inspired architecture consisting of mapper and reducer phases.

### Diagram 1: Process and Thread Flow
![Diagram 1: Process and Thread Flow](diagram1.png)  
*Figure 1: Main process divides data among workers (threads or processes), which perform mapping and send results back to the reducer.*

### Discussion of Code Structure
- Mapper Phase: Each thread or process sorts its chunk or finds a local maximum.  
- Reducer Phase: The main process merges sorted chunks or reads the final global maximum.  
- Communication:  
  - Threads share memory directly.  
  - Processes use System V shared memory to exchange data.  

This structure emulates the design of a distributed MapReduce system where work is divided and combined efficiently.

### Diagram 2: IPC and Communication Flow
![Diagram 2: IPC and Communication Flow](diagram2.png)  
*Figure 2: Workers communicate through shared memory, writing results that the reducer later reads and aggregates.*

---

## 4. Description of the Implementation

### Tools or Libraries Used
- Language: C  
- Libraries: `pthread.h`, `sys/shm.h`, `semaphore.h`, `time.h`

### Process Management
- Workers are created using fork() and synchronized with wait().  
- Shared memory segments are allocated using shmget() and attached via shmat().

### IPC Mechanism
- Shared memory is used for communication between processes.  
- Data arrays and shared buffers are mapped to a common memory space so all worker processes can read and write concurrently.  
- This method was chosen for efficiency and direct data access.

### Data Transfer Between Mapper and Reducer
- Each worker (mapper) writes results (sorted chunks or local maxima) into shared memory.  
- The reducer (main process) collects data from the shared memory and performs merging or aggregation.

### Threading
- Manual thread creation using pthread_create().  
- Threads are synchronized using pthread_join() after computation.  
- Each thread works on a distinct portion of the array.

### Synchronization Strategy and Implementation
![Diagram 3: Synchronization Mechanism](diagram3.png)  
*Figure 3: Workers must acquire a mutex or semaphore before writing to shared memory, ensuring only one updates the shared data at a time.*

- Threads: Use mutex locks to control concurrent access to shared variables.  
- Processes: Use semaphores to enforce mutual exclusion when writing shared results.  
- This prevents race conditions and ensures correct data aggregation.

### Performance Evaluation Methods
- Timing: Measured using clock_gettime() for precise execution time.  
- Resource Usage: Basic memory and CPU metrics collected using getrusage().  
- Results compared between threading and processing modes to analyze efficiency.

---

## 5. Performance Evaluation

### Correctness Check (N = 32)
- Sorting results confirmed with output showing sorted=yes.  
- Max aggregation correctly printed the maximum integer from the array.  
- Both threading and processing implementations passed basic validation.

### Performance Assessment (N = 131,072)
- Threads performed faster overall because they share memory directly.  
- Processes had slightly higher latency due to IPC overhead and context switching.  
- Increasing workers improved speed until 4 threads; after that, synchronization and merging overhead limited performance.

**Example Output:**
```
[thread_sort] N=131072 workers=4 time=0.012 s sorted=yes
[process_sort] N=131072 workers=4 time=0.017 s sorted=yes
[thread_max] N=131072 workers=8 time=0.004 s max=2147482001
```

### Timing Comparison and Discussion
- Threads achieved lower execution times due to lower communication overhead.  
- Processes required explicit synchronization via semaphores, slowing performance.  
- The balance between parallelism and synchronization cost became evident beyond four workers.

### Discussion on Synchronization
- Mutexes and semaphores ensured correctness when multiple workers accessed shared memory.  
- Without synchronization, race conditions produced inconsistent maximum values or unsorted segments.

---

## 6. Conclusion

### Key Findings
- Multithreading provided better speed due to shared memory access.  
- Multiprocessing showcased explicit inter-process synchronization and IPC techniques.  
- Parallelism improved performance but reached diminishing returns beyond four workers due to merging overhead.

### Challenges Faced
- Implementing process-shared semaphores on macOS required troubleshooting.  
- Merging sorted chunks efficiently was challenging during initial testing.

### Limitations and Improvements
- Future versions could use a multi-level merging algorithm to reduce bottlenecks.  
- Adding per-worker timing logs could better illustrate performance variations.  

---

## Use of AI Tools

I used ChatGPT (GPT-5, OpenAI) to:
- Clarify technical concepts such as threading, multiprocessing, IPC, and synchronization.  
- Structure and refine this report to align with project guidelines.  
- Improve formatting, grammar, and organization.

All final code development, testing, and validation were performed by me.

---
