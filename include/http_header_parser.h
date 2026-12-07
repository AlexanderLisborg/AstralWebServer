#ifndef __http_header_parser__
#define __http_header_parser__
#include "http_global.h"

int parse_header(http_header_args_t * const header,char* const request);

#endif // Guard