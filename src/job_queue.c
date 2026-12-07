#include "job_queue.h"

void job_queue_block_enqueues_and_wait_until_empty(job_queue_t *q){
    pthread_mutex_lock(&(q->tailMutex));
    int temp;
    while(!(q->head== NULL && q->tail==NULL)){
        pthread_cond_wait(&(q->waitUntilEmpty),&(q->tailMutex));
    }
    pthread_mutex_unlock(&(q->tailMutex));
}

int job_queue_init(job_queue_t *const q, void (*jobFun) (int,char*) ,int capacity,enum SCHEDALG schedalg,char* logFileName){
    int log_fd = -1;
    if (logFileName) {
        close(open(logFileName, O_WRONLY | O_CREAT | O_APPEND, 0644));
        q->logFileName = logFileName;
    } else q->logFileName = NULL;
    switch(schedalg){
        case FIFO: q->schedalg = FIFO; break;
        case SFF: q->schedalg = SFF; break;
        default: q-> schedalg = FIFO;
    }
    q->jobFun = jobFun;
    assert(!sem_init(&(q->dequeueAccess), 0, 0)); // TODO: replace assert with ass 
    assert(!sem_init(&(q->enqueueAccess), 0, capacity)); // TODO: replace assert with ass
    pthread_mutex_init(&(q->headMutex),NULL); 
    pthread_mutex_init(&(q->tailMutex),NULL);
    pthread_cond_init(&(q->waitUntilEmpty),NULL);
}

int job_queue_enqueue(job_queue_t * q, int fd, int jobSize,char* line){
    if (q->logFileName) {
        int logFd =open(q->logFileName, O_WRONLY | O_CREAT | O_APPEND, 0644);
    }
    sem_wait(&(q->enqueueAccess));
    job_t *tmp = (job_t*) malloc(sizeof(job_t));
    assert(tmp!=NULL);// TODO: replace assert with ass 
    tmp -> next = NULL;
    tmp -> size = jobSize;
    tmp -> line = line;
    tmp -> fd = fd;
    // CRITICAL SECTION START
    pthread_mutex_lock(&(q->tailMutex));
    if(q->tail==NULL && q->head == NULL){
        pthread_mutex_lock(&(q->headMutex));
        q->head = q -> tail = tmp;
        pthread_mutex_unlock(&(q->headMutex));
    } else {
        if(q->schedalg == SFF){ // Sorted insert
            job_t *j = (q->head);
            pthread_mutex_lock(&(q->headMutex));
            if(jobSize<=j->size){ // Insert head
                tmp->next = q->head;
                q->head = tmp;
            } else{
                int index=0;
                // Iterate over queue
                while(1){
                    if(j==q->tail){ // Insert tail
                        j->next = tmp;
                        q->tail = tmp;
                        break;
                    }
                    if(jobSize <= j->next->size){
                        // stop and insert
                        tmp->next = j->next;
                        j->next = tmp;
                        break;
                    }
                    index++;
                    j = j->next; // next
                }
            }
            pthread_mutex_unlock(&(q->headMutex));
            
        } else { // FIFO insert
            q->tail->next = tmp;
            q->tail=tmp;
        }
    }
    
    sem_post(&(q->dequeueAccess));
    pthread_mutex_unlock(&(q->tailMutex));
    // CRITICAL SECTION END
};

int job_queue_execute(job_queue_t * const q){
    sem_wait(&(q->dequeueAccess));
    // CRITICAL SECTION START
    pthread_mutex_lock(&(q->headMutex));
    job_t *tmp = q->head;
    job_t *newHead = tmp->next;
    if(q->head==q->tail) q->tail = newHead;
    q->head = newHead; 
    if(q->head==NULL && q->tail==NULL)
        pthread_cond_signal(&(q->waitUntilEmpty));
    sem_post(&(q->enqueueAccess));
    // CRITICAL SECTION END
    pthread_mutex_unlock(&(q->headMutex));
    // Execute popped job...
    
    q->jobFun(tmp->fd,tmp->line);
    free(tmp);
    return 0;
};