#ifndef __http_helper__
#define __http_helper__

#include "astral_global.h"

// Parse http request and handle it appropriately.
int handle_http_request(int fd, char* request,pathmap_t * pathmap);

#endif // guard