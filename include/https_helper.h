#ifndef __https_helper__
#define __https_helper__

#include "astral_global.h"

// Parse https request and handle it appropriately.
int handle_https_request(int fd, char* request,pathmap_t * pathmap);

#endif // guard