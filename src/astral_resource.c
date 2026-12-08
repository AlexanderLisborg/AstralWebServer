#include "astral_resource.h"
#include "astral_server.h"
#include <stdio.h>
#include "string.h"
#include "http_helper.h"
#include "http_global.h"
#include "job_queue.h"
#include "astral_error.h"
#include "astral_mime.h"
#include <time.h>
#include <unistd.h>
#include <sys/socket.h>
#include <errno.h>
#include <sys/stat.h>

int _check_uri(char_span_t const uri);
int _make_path_ALLOCATE(char** const pathALLOCATE, char_span_t const uri,pathmap_t const pathmap);
int _check_path(char * const path, unsigned int const pathLength);
int _make_stat(struct stat * const statBuffer, char * const path);
int _check_stat(struct stat * const statBuffer);
int _check_access(char * const path);

// Tries to find the requested resource. The requested file may not exist
// or may be inaccessible for a number of reasons, in these cases, return
// corresponding astral error code. If the file is accessible and allowed,
// return 0 and write relative file path to filePathBuffer. The file can
// then be served with the appropriate protocol (plaintext TCP/ TLS using 
// OpenSSL)
int find_resource(astral_resource_t* const resource,char_span_t const uri,pathmap_t * const pathmap){
    int suc = _check_uri(uri);
    if(suc!=0)
        return suc;

    
    // Find query string in URI. If found, replace ? with \0
    // such that path is consistent. Also make query pointer
    // point to the charater after where the ? was.
    char *query = memchr(uri.head,'?',uri.length);
    if(query!=NULL){
        *query++ = '\0';
    }

    // Construct path according to URI
    char* path; // below function allocates memory and sets path
    int pathLength = _make_path_ALLOCATE(&path, uri, *pathmap);
    printf("Finding resource %s\n",path);
    // Check for illegal escape sequence ".." in path.
    suc = _check_path(path,pathLength);
    if(suc!=0){
        return suc;
    }

    // Find filename by what is after the last /
    char *fileName;
    for(int i = pathLength ; i >= 0 ; i--){
        if(path[i]=='/'){
            fileName=(path+i+1);
            break;
        }
    }
    
    // Read file info into statBuffer.
    // TODO: fix rare race condition:
    // between the reading and checking of stat(and later serving of 
    // file), if the file changes because of external effects, it might 
    // check an outdated value or serve a file according to an outdated 
    // value, leading to incorrect behaviour.
    struct stat statBuffer;
    suc = _make_stat(&statBuffer,path);
    if(suc!=0){
        return suc;
    }

    // Check stat such that the file is valid.
    suc = _check_stat(&statBuffer);
    if(suc!=0){
        return suc;
    }

    // Check access rights to file by running user.
    suc = _check_access(path);
    if(suc!=0){
        return suc;
    }


    // Temporary hard coded implementation for serving brotil
    // compressed files. TODO : Implement general soluton
    // for compressed files. This requires a general solution
    // for generating dynamic HTTP headers aswell as parsing
    // HTTP headers since "accepted-encoding" header needs to
    // be parsed.
    enum http_encoding contentEncoding=NO_ENCODING;
    char *compressionPart;
    if((compressionPart = strstr(fileName,".br")) != NULL){
        *compressionPart = '\0';
        contentEncoding = BR;
    }

    // Find mime name
    char *mimeName = (char*) malloc(200*sizeof(char));
    char *contentType = (char*) malloc(250*sizeof(char));
    suc = find_mime_name(fileName,&mimeName);
    if(suc==E_MIME_TYPE_NOT_FOUND){
        *contentType = '\0';
    } else {
        sprintf(contentType,"Content-Type: %s\r\n",mimeName);
    }
    if(contentEncoding!=NO_ENCODING){
        *compressionPart = '.';
    }
    
    // Update resource struct and return 0
    resource->filePath = path; // remember, path is allocated
    resource->size = statBuffer.st_size;
    resource->mimeName = mimeName;
    resource->encoding = contentEncoding;
    return 0; //Success
}

// Check uri length. On success, return 0. On failure, return
// astral error code.
int _check_uri(char_span_t const uri){
	// Check uri length
	if(uri.length>ASTRAL_MAX_URI_LENGTH){
		return E_URI_TOO_LONG;
	}
	return 0;
}

// Construct path according to uri, allocate memory for path
// and set pathAllocate to beginning of allocation. If uri is 
// mapped to a filepath in pathmap, allocate and set that path
// instead. On success, return 0. On failure, return astral
// error code. 
int _make_path_ALLOCATE(char** const pathALLOCATE, char_span_t const uri,pathmap_t const pathmap){
	char* path=NULL;
	for(int i = 0 ; i < pathmap.size ; i++){
		if(strncmp(uri.head,pathmap.map[i].key,uri.length)==0){
			size_t valueLen = strnlen(pathmap.map[i].value,ASTRAL_MAX_URI_LENGTH);
			if(valueLen>=ASTRAL_MAX_URI_LENGTH){continue;}
			
			// Make space for adding . or ./ automatically.
			int pathLen=valueLen;
			if(*(pathmap.map[i].value)!='.'){
				if(*(pathmap.map[i].value)!='/'){
					pathLen++;
				}
				pathLen++;
			}
			// Allocate memory with space for string terminator.
			path = (char*) malloc(sizeof(char)*(pathLen+1));
			enforce(path!=NULL,"Failed malloc.");
			strncpy(path+(valueLen-pathLen),pathmap.map[i].value,valueLen);
			// Since all paths are relative, add . or ./ 
			// automatically if the mapped to path does 
			// not contain them
			if(pathLen-valueLen == 1){*path='.';}
			else if(pathLen-valueLen == 2){*path='.'; *(path+1)='/';}
			// Insert string terminator at end
			path[pathLen+1] = '\0';
			*pathALLOCATE = path;
			return pathLen;
		}
	}
	path = (char*) malloc(sizeof(char)*(uri.length+2));
	enforce(path!=NULL, "Failed malloc.");
	strncpy(path+1,uri.head,uri.length);
	// Construct beginning and string terminator of path.
	*path = '.';
	path[uri.length+1] = '\0';
	*pathALLOCATE = path;
	return (uri.length+1);
}

// Check path for illegal escape sequence. On success, return 0.
// On failure, return astral error code.
int _check_path(char * const path, unsigned int const pathLength){
	// Check illegal escape sequence ".." in path.
	if((memmem(path, pathLength, "..", 2)!=0 )){
		return E_URI_ESCAPE_SEQUENCE_FOUND;
	}
	return 0;
}

// Try to read file information into statBuffer. On success,
// return 0. On failure, return astral error code.
int _make_stat(struct stat * const statBuffer, char * const path){
	// Init file stat for further checks
	if(lstat(path,statBuffer)==-1){
		switch(errno){ //TODO: Implement all possible lstat errors
			case ENOENT:
				return E_FILE_DNE;
		}
	}
	return 0;
}

// Check stat for illegal filetype, illegal file size. 
// On success, return 0. On failure, return astral error code.
int _check_stat(struct stat * const statBuffer){
	// Check if file is non-regular (socket,symbolic link, block device, directory, character device, FIFO)
	if(!S_ISREG((*statBuffer).st_mode)){
		return E_FILE_IS_NON_REGULAR;
	}

	// Check if file is empty
	if((*statBuffer).st_size==0){
		return E_FILE_IS_EMPTY;
	}

	// Check if file is too large
	if((*statBuffer).st_size>ASTRAL_MAX_RESOURCE_SIZE){
		return E_FILE_TOO_LARGE;
	}

	return 0;
}
// Check user access of file. On success, return 0. On
// failure, return astral error code. 
int _check_access(char * const path){
	// Check read access
	if(access(path,R_OK)!=F_OK){
		return E_FILE_READ_ACCESS_DENIED;
	}
	return 0;
}