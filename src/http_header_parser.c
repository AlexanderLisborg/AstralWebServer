#include "http_header_parser.h"
#include "astral_global.h"
#include "string.h"


// Parse http header, fill out the supplied instance 
// of the http_header_args struct accordingly. The values
// in the struct can hereafter be used to handle the request
// appropriately.
int parse_header(http_header_args_t * const header,char* const request){
	int i = 0;
	if(strncmp(request,"GET ",4)==0){
		header->method = GET;
		i+=4;
	}
	int uriStart = i;
	for(; i < ASTRAL_MAX_URI_LENGTH + uriStart ; i++){
		if(request[i]==' '){
			break;
		}
	}
	if(i<=ASTRAL_MAX_URI_LENGTH+uriStart){
		char_span_t sp = {(request + uriStart), i - uriStart};
		header->resourceURI = sp;
	}
	i++;

	if(strncmp((request+i),"HTTP/1.1",8)==0){
		header->versionMajor=1;
		header->versionMinor=1;
		i+=8;
	}
	return 0;
}