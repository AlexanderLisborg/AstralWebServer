#ifndef __astral_mime__
#define __astral_mime__

// Mime types are derived from file name extensions.
// A possible addition is deriving the type from shebangs
// also.

#include <string.h>
#include "astral_error.h"
#include "astral_global.h"

#define NR_OF_MIME_TYPES 690

// Initialized in astral_mime.c
extern char * const mimeNames[NR_OF_MIME_TYPES];
extern char * const mimeEndings[NR_OF_MIME_TYPES];

int find_mime_name(char* const fileNameCStr,char ** const mimeTypeNameBuffer);


#endif // Guard