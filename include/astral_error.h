#ifndef __astral_error__
#define __astral_error__

#include <stdlib.h>
#include <stdio.h>

// Helper macro, define enum entry
#define _GEN_ENUM(ENUM) ENUM,
// Helper macro, make string entry of macro name
#define _GEN_STRING(ENUM) #ENUM,

// Define new errors by modifying this generator
// macro.
#define _FOREACH_ERROR(GEN) \
    GEN(E_URI_TOO_LONG) \
    GEN(E_URI_EMPTY_STRING) \
    GEN(E_URI_IS_STATIC) \
    GEN(E_URI_ESCAPE_SEQUENCE_FOUND) \
    GEN(E_FILE_DNE) \
    GEN(E_FILE_READ_ACCESS_DENIED) \
    GEN(E_FILE_IS_NON_REGULAR) \
    GEN(E_FILE_IS_EMPTY) \
    GEN(E_FILE_TOO_LARGE) \
    GEN(E_FILE_SEND_FAILED) \
    GEN(E_PATHMAP_ENTRY_IS_INVALID) \
    GEN(E_PATHMAP_ENTRY_KEY_TOO_LONG) \
    GEN(E_PATHMAP_ENTRY_VALUE_TOO_LONG) \
    GEN(E_PATHMAP_ENTRY_KEY_IS_EMPTY) \
    GEN(E_PATHMAP_ENTRY_VALUE_IS_EMPTY) \
    GEN(E_MIME_TYPE_NOT_FOUND) \
    GEN(E_HTTP_HEADER_INVALID) \
    GEN(E_SSL_ACCEPT_FAILED) \

// All errors should be handled without crashing. (non-fatal)
// For fatal errors, use enforce.
typedef enum _astral_error {
    _FOREACH_ERROR(_GEN_ENUM) \
    NUMBER_OF_ASTRAL_ERRORS
} astral_error_t;

// C-string representations of macro names.
extern const char* astralErrorStr[NUMBER_OF_ASTRAL_ERRORS];

// Basically assert. Unlike assert, this macro does not
// get excluded when DEBUG is unset. Use to define scenarios 
// where the program should crash. Unexpected behavior 
// should crash the server. This may be extended to also log.
// TODO : Add arbitrairly many arguments such that detailed
// descriptions can be given. Maybe as formatted string.
#define enforce(expression,description)  \
    ({if(expression);else{fprintf(stderr,"%s:%u: fatal error '%s' exiting...\n", __FILE__, __LINE__, (description)); exit(1);}})


#endif // Guard