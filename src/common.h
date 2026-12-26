#ifndef COMMON_H
#define COMMON_H
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#define MAX_B 26
#define MAX_T 64

typedef struct {
    char name;
    int *data, capacity, head, tail, count;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty, not_full;
} Buffer;
typedef struct {
    char name[16];
    int in, out, delay, special;
    pthread_t tid;
    unsigned long produced, consumed, waits;
    double wait_ms;
    atomic_int held, wanted, blocked;
} Worker;
extern Buffer buffers[MAX_B];
extern Worker workers[MAX_T];
extern int nb, nw, duration;
extern atomic_int stopped, ready;
extern double start_ms;
double now_ms(void);
void pause_ms(int ms);
int parse_config(const char *path);
void init_buffer(Buffer *b, char name, int cap);
int put(Buffer *b, Worker *w, int value);
int take(Buffer *b, Worker *w, int *value);
void *worker_run(void *arg);
void log_event(Worker *w, const char *event, Buffer *b, int value);
#endif
