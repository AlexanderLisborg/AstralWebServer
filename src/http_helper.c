
#include "http_helper.h"
#include "http_header_factory.h"
#include "astral_mime.h"
#include <string.h>
#include <sys/socket.h>
#include <sys/sendfile.h>
#include <unistd.h>
#include <fcntl.h>

// HTTP/1.0 syntax sourced from https://www.w3.org/Protocols/HTTP/1.0/spec.html#Request

// Serve standard error page.
void http_serve_error(int const socketFd, astral_error_t const error){
	fprintf(stdout,"Served standard error page. Cause: %s\n",astralErrorStr[error]);
	//TODO : Evaluate strings at compile time rather than run time.
	char errorPageFallback[512];
	sprintf(errorPageFallback, ""
		"<!DOCTYPE HTML>\r\n"
		"<html>\r\n"
		"\t<h1>403 Forbidden</h1>\r\n"
		"<!html>\r\n\r\n"
	);

	char headerBuf[512];
	sprintf(headerBuf, ""
		"HTTP/1.0 200 OK\r\n"
		"Server: WebServer\r\n"
		"Content-Length: %u\r\n"
		"Content-Type: text/html\r\n\r\n"
	,strnlen(errorPageFallback,512));
	int sc1 = send(socketFd,headerBuf,strnlen(headerBuf,512),MSG_MORE);
	int sc2 = send(socketFd,errorPageFallback,strnlen(errorPageFallback,512),0);
	// TODO: Handle error instead of crashing
	enforce(sc1==strnlen(headerBuf,512), "Failed writing to socket.");
	enforce(sc2==strnlen(errorPageFallback,512), "Failed writing to socket.");
}

// Construct http header and send open file from fileFd to 
// socketFd by sendfile(). Returns astral error code on error.
int http_serve_resource(int const socketFd, astral_resource_t resource){
	int fileFd = open(resource.filePath,O_RDONLY);
	enforce(fileFd!=-1,"Failed opening requested file.");
	unsigned int const headerBufSize = 512;
	char headerBuf[headerBufSize];
	int suc = construct_resource_response_header(headerBuf,resource);
	if(suc != 0){return suc;}
	int sc = send(socketFd,headerBuf,strnlen(headerBuf,headerBufSize),MSG_MORE);
	// TODO: Handle error instead of crashing
	enforce(sc==strnlen(headerBuf,headerBufSize), "Failed writing to socket.");	
	sc = sendfile(socketFd,fileFd,NULL,resource.size);
	if(sc!=resource.size){return E_FILE_SEND_FAILED;}
	return 0;
}