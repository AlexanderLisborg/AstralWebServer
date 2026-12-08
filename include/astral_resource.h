#ifndef __resource_interface__
#define __resource_interface__

#include "http_global.h"
#include "astral_global.h"

typedef struct astral_resource{
    char *filePath;
    unsigned int size;
    enum http_encoding encoding;
    char *mimeName;
}astral_resource_t;

int find_resource(astral_resource_t* const resourceBuffer,char_span_t const uri,pathmap_t * const pathmap);

#endif // Guard
