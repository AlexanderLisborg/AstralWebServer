#ifndef __astral_server__
#define __astral_server__

#include "job_queue.h"

enum PROTOCOL {
    TCPHTTP,TCPHTTPS
};

typedef struct server_conf{
    char * const rootDir;
    unsigned int const port; 
    unsigned int const nrOfThreads;
    unsigned int const jobQueueBufferSize;
    enum SCHEDALG const schedulerAlgorithm;
    char * const logFileName;
    enum PROTOCOL const proto;
} server_conf_t;

int run(server_conf_t conf);

#endif // Guard