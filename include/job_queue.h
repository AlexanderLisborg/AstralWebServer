#ifndef __job_queue__
#define __job_queue__

#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <openssl/ssl.h>
#include "astral_global.h"
// Michael Scott concurrent queue with separate 
// mutexes for head and tail. Modified as a job queue.

// The scheduling algorithm determines which jobs get 
// prioritized when many are queued.
enum SCHEDALG {
  FIFO, // First in first out
  SFF, // Largest file size first (may starve small files with current implementation)
};

typedef struct job{
    int fd;
    char* line;
    int size;
    enum PROTOCOL proto;
    SSL * ssl;
    struct job* next;
}job_t;

typedef struct job_queue_t{
    sem_t dequeueAccess;
    sem_t enqueueAccess;
    job_t *head;
    job_t *tail;
    void(*jobFun) (int,char*,enum PROTOCOL,SSL *);
    enum SCHEDALG schedalg;
    pthread_mutex_t headMutex;
    pthread_mutex_t tailMutex;
    pthread_cond_t waitUntilEmpty;
    char* logFileName;
}job_queue_t;

void job_queue_block_enqueues_and_wait_until_empty(job_queue_t *q);
int job_queue_init(job_queue_t *const q, void (*jobFun) (int const, char*,enum PROTOCOL,SSL *) ,int capacity,enum SCHEDALG schedalg,char* logFileName);
int job_queue_enqueue(job_queue_t * q, int fd, int jobSize,char* line,enum PROTOCOL proto, SSL * ssl);
int job_queue_execute(job_queue_t * const q);
/*
void append_log(char *buf, int stage, char *reqLine, int id, double now, double arrival) {
    size_t len = strlen(buf);
    if (len >= 1024 - 1) return;

    char *p = buf + len;
    size_t room = 1024 - len;

    switch (stage) {
    case 0:
        snprintf(p, room, "%.4fs [Thread Main] Arrived - request: %s\n", now, reqLine);
        break;
    case 1:
        snprintf(p, room, "%.4fs [Thread %d] Started - request: %s (%.4fs waiting)\n", now, id, reqLine, now - arrival);
        break;
    case 2:
        snprintf(p, room, "%.4fs [Thread %d] Completed - request: %s (%.4fs total)\n", now, id, reqLine, now - arrival);
        break;
    }
};*/

#endif // guard