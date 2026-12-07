#include "astral_server.h"
#include <stdio.h>
#include "string.h"
#include "http_helper.h"
#include "socket_helper.h"
#include "job_queue.h"
#include "astral_error.h"
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>

int _server_loop_tcphttp(int const listenerSocketFd, job_queue_t * q);
int _server_loop_tcphttps(int const listenerSocketFd, job_queue_t const * const q);
void _job_fun(int const fd, char * const readBuffer);
void * _thread_handler(void *arg);
void _set_socket_timeout(int const fd, int const seconds);

int run(server_conf_t conf){
    // Change directory
    enforce(
		chdir(conf.rootDir)==0,
		"Failed change dir."
	); 

    int listenerSocketFd = instantiate_tcp_listener(conf.port);
	// Init worker pool
	job_queue_t *q;
	q = (job_queue_t*)malloc(sizeof(job_queue_t));
	job_queue_init(q,_job_fun,conf.jobQueueBufferSize,conf.schedulerAlgorithm,conf.logFileName);
	pthread_t threads[conf.nrOfThreads];
	for(int i = 0 ; i < conf.nrOfThreads; i++){
		enforce(
			pthread_create(&threads[i],NULL,&_thread_handler,q)==0,
			"Failed creation of thread."
		); 
	}

    while (1) {
        switch(conf.proto){
            case TCPHTTP: _server_loop_tcphttp(listenerSocketFd,q);
            break;
            case TCPHTTPS: _server_loop_tcphttps(listenerSocketFd,q);
            break;
        }
	}
	return 0;
}

int _server_loop_tcphttp(int const listenerSocketFd, job_queue_t * q){
    int connectionSocketFd = accept_tcp_connection(listenerSocketFd);
    // Note: Everything after the TCP connection has been established 
    // can be done in worker threads instead of main thread...
    _set_socket_timeout(connectionSocketFd,3);
    // Set SO_LINGER such that closing of the socket happens
    // as expected. (close() and shutdown() will wait for socket 
    // content to be sent before killing socket.)
    int tmp = 1;
    setsockopt(connectionSocketFd,SOL_SOCKET,SO_LINGER,&tmp,sizeof(tmp));

    char *readBuffer = (char*) malloc(MAX_HTTP_REQUEST_SIZE);
    enforce(readBuffer!=NULL, "Failed malloc.");
    int readBytes = read(connectionSocketFd,readBuffer,MAX_HTTP_REQUEST_SIZE);
    
    //printf("Read %d bytes : %s \n",readBytes,readBuffer);
    // Blocking enqueue TODO: Pass file size so 
    // Shortest File First scheduling works
    job_queue_enqueue(q,connectionSocketFd,0xFFFFFFFF,readBuffer);
    return 0;
}

int _server_loop_tcphttps(int const listenerSocketFd, job_queue_t const * const q){
    printf("Ran loop tcphttps\n");
    return 0;
}

// Job function for worker threads to execute
void _job_fun(int const fd, char* const readBuffer){
	pathmapping_t mapping[] = {{"/","./default.html"}}; 
	pathmap_t pathmap = {mapping,1};
	handle_http_request(fd,readBuffer,&pathmap);
	enforce(
		fixed_close_socket(fd)==0,
		"Failed closing socket."
	);
	free(readBuffer);
	return;
};

// Main loop for worker threads. 
void * _thread_handler(void *arg){
	job_queue_t *q = (job_queue_t *) arg;
	while(1){
		assert(!job_queue_execute(q)); // Blocked when empty TODO: replace assert with ass 
	}
};
// Straight up kill the socket after some time. (Will cause read errors for blocked
// processeses waiting to read the socket!)
void _set_socket_timeout(int const fd, int const seconds) { 
    struct timeval tv;
    tv.tv_sec  = seconds;
    tv.tv_usec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    //setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}