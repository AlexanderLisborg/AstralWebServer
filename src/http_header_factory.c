#include "http_header_factory.h"
#include <string.h>
#include <stdio.h>

int construct_resource_response_header(char * buffer, astral_resource_t resource){
    char content_type[100] = "";
    char * content_encoding = "";
    char content_length[50] = "";
    switch(resource.encoding){
        case BR: content_encoding = "Content-Encoding: br\r\n"; break;
        case GZIP: content_encoding = "Content-Encoding: gzip\r\n"; break;
    }

    if(resource.mimeName!=NULL){
        sprintf(content_type,"Content-Type: %s\r\n",resource.mimeName);
    }

    if(resource.size){
        sprintf(content_length, "Content-Length: %u\r\n",resource.size);
    }

    sprintf(buffer,"HTTP/1.0 200 OK\r\n"
		"Server: AstralWebServer\r\n"
		"%s"
		"%s"
		"%s"
		"\r\n",
        content_length,
        content_type,
        content_encoding
    );
    return 0;
}
