#include <stdio.h>
#include "string.h"
#include "job_queue.h"
#include "astral_error.h"
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include "astral_server.h"



char defaultRoot[] = "../html";



void job_fun(int,char*);
void *thread_handler(void *);
int request_parse_uri(char *uri, char *filename, char *cgiargs);
void set_socket_timeout(int, int);
 
int main(int argc, char *argv[]) {
    int c;
    char *rootDir = defaultRoot;
    int port = 10000;
	int nrOfThreads = 1;
	int jobQueueCapacity = 1;
	char* logFileName = NULL;
	enum SCHEDALG schedalg = FIFO;
	char isHttps=0;
    
    while ((c = getopt(argc, argv, "d:p:t:b:s:g")) != -1)
	switch (c) {
	case 'd':
	    rootDir = optarg;
	    break;
	case 'p':
	    port = atoi(optarg);
	    break;
	case 't':
		nrOfThreads = atoi(optarg);
		break;
	case 'b':
		jobQueueCapacity = atoi(optarg);
		break;
	case 's':
		if(!strcmp(optarg,"SFF")){
			schedalg = SFF;
		}
		break;
	case 'l':
		logFileName = optarg;
		break;
	case 'g':
		isHttps=1;
		break;
	default:
	    fprintf(stderr, "usage: server [-d basedir] [-p port] [-t threads] [-b buffers] [-s schedalg]\n");
	    exit(1);
	}

	// construct conf according to command line args. 
	server_conf_t conf = {
		.rootDir=rootDir,
		.port=port,
		.nrOfThreads=nrOfThreads,
		.jobQueueBufferSize=jobQueueCapacity,
		.schedulerAlgorithm=schedalg,
		.logFileName=logFileName,
		.proto=isHttps?TCPHTTPS:TCPHTTP
	};
	run(conf);
	
}