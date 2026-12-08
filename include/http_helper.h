#ifndef __http_helper__
#define __http_helper__

#include "astral_resource.h"
#include "http_global.h"
#include "astral_error.h"

int http_serve_resource(int const socketFd, astral_resource_t resource);
void http_serve_error(int const socketFd, astral_error_t const error);

#endif // guard