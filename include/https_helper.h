#ifndef __https_helper__
#define __https_helper__

#include "astral_resource.h"
#include "astral_error.h"
#include <openssl/ssl.h>

int ssl_init(SSL ** const ssl,int connectionFd);
int https_serve_resource(SSL *ssl, astral_resource_t resource);
void https_serve_error(SSL *ssl, astral_error_t const error);

#endif // guard