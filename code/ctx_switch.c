/*
 * ctx_switch.c
 * Context Switch Latency Measurement — Raspberry Pi 4
 * EE P 522 A Wi 26 — Assignment 3
 *
 * Compile: gcc -O2 -o ctx_switch ctx_switch.c -lpthread -lrt
 *
 * Run real-time mode:  sudo ./ctx_switch rt
 * Run normal mode:          ./ctx_switch
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdint.h>
#include <sched.h>

#define NUM_SWITCHES    10000
#define NSEC_PER_SEC    1000000000L

static sem_t sem_ping;
static sem_t sem_pong;
static struct timespec t_start;
static struct timespec t_end;

static int64_t diff_ns(struct timespec *a, struct timespec *b)
{
    return (int64_t)(b->tv_sec  - a->tv_sec)  * NSEC_PER_SEC
         + (int64_t)(b->tv_nsec - a->tv_nsec);
}

static void *thread_ping(void *arg)
{
    int i;
    int half = NUM_SWITCHES / 2;

    clock_gettime(CLOCK_MONOTONIC, &t_start);

    for (i = 0; i < half; i++) {
        sem_post(&sem_ping);
        sem_wait(&sem_pong);
    }

    return NULL;
}

static void *thread_pong(void *arg)
{
    int i;
    int half = NUM_SWITCHES / 2;

    for (i = 0; i < half; i++) {
        sem_wait(&sem_ping);
        sem_post(&sem_pong);
    }

    clock_gettime(CLOCK_MONOTONIC, &t_end);

    return NULL;
}

int main(int argc, char *argv[])
{
    pthread_t      ping_tid, pong_tid;
    pthread_attr_t attr;
    struct sched_param sp;
    int64_t        total_ns;
    double         avg_us;
    int            use_rt = 0;

    if (argc > 1 && strcmp(argv[1], "rt") == 0) {
        use_rt = 1;
    }

    if (sem_init(&sem_ping, 0, 0) != 0) {
        perror("sem_init ping");
        return EXIT_FAILURE;
    }
    if (sem_init(&sem_pong, 0, 0) != 0) {
        perror("sem_init pong");
        return EXIT_FAILURE;
    }

    pthread_attr_init(&attr);

    if (use_rt) {
        sp.sched_priority = 50;
        pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
        pthread_attr_setschedparam(&attr, &sp);
        pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    } else {
        sp.sched_priority = 0;
        pthread_attr_setschedpolicy(&attr, SCHED_OTHER);
        pthread_attr_setschedparam(&attr, &sp);
        pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    }

    printf("Context Switch Latency Benchmark\n");
    printf("Board    : Raspberry Pi 4 Model B\n");
    printf("Switches : %d\n", NUM_SWITCHES);
    printf("Scheduler: %s\n", use_rt ?
           "SCHED_FIFO priority 50 (real-time)" :
           "SCHED_OTHER (normal)");
    printf("----------------------------------\n");

    pthread_create(&pong_tid, &attr, thread_pong, NULL);
    pthread_create(&ping_tid, &attr, thread_ping, NULL);

    pthread_join(ping_tid, NULL);
    pthread_join(pong_tid, NULL);

    total_ns = diff_ns(&t_start, &t_end);
    avg_us   = (double)total_ns / NUM_SWITCHES / 1000.0;

    printf("Total time    : %.3f ms\n", total_ns / 1e6);
    printf("Avg per switch: %.2f us  (%ld ns)\n",
           avg_us, total_ns / NUM_SWITCHES);

    printf("\nInterpretation:\n");
    if (avg_us < 5.0) {
        printf("  Excellent — near real-time performance\n");
    } else if (avg_us < 20.0) {
        printf("  Typical Linux result\n");
        printf("  Pi is NOT a real-time OS — jitter present\n");
    } else {
        printf("  High latency — check for background processes\n");
    }

    sem_destroy(&sem_ping);
    sem_destroy(&sem_pong);
    pthread_attr_destroy(&attr);

    return EXIT_SUCCESS;
}
