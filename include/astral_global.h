#ifndef __astral_global__
#define __astral_global__

// Arbitrary macro values, may be subject to change
#define ASTRAL_MAX_URI_LENGTH 1024
#define ASTRAL_MAX_REQUEST_LENGTH 2048
#define ASTRAL_MAX_RESOURCE_SIZE 1073741824 // 1 GB
#define ASTRAL_READ_CHUNK_SIZE 2097152 // 2 MB
#define ASTRAL_MAX_FILE_NAME_LENGTH 128
#define MAX_HTTP_REQUEST_SIZE 8192

typedef struct pathmapping{
	char key[ASTRAL_MAX_URI_LENGTH];
	char value[ASTRAL_MAX_URI_LENGTH];
}pathmapping_t;

typedef struct pathmap{
	pathmapping_t* map;
	unsigned int size;
} pathmap_t;

enum PROTOCOL {
    TCPHTTP,TCPHTTPS
};

#endif // Guard