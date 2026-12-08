#include "astral_error.h"
#include "http_header_factory.h"
#include "astral_resource.h"
#include "astral_mime.h"

#include <string.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/sendfile.h>
#include <unistd.h>

#include <openssl/ssl.h>
#include <openssl/err.h>

static const char cache_id[] = "Astral Web Server";

// SSL init based on recommendations from https://www.ncsc.gov.uk/guidance/using-tls-to-protect-data
// And example https://github.com/openssl/openssl/blob/master/demos/guide/tls-server-block.c
int ssl_init(SSL ** const ssl,int connectionFd){
	SSL_load_error_strings();
	OpenSSL_add_ssl_algorithms();
	// Init default context.
	SSL_CTX * ctx = SSL_CTX_new(TLS_server_method());
	enforce(ctx,"Failed creating ssl context.");
	// Load certificate into context.
	enforce(SSL_CTX_use_certificate_chain_file(ctx,"../server.crt")==1,"Failed loading certificate file.");
	// Load privatekey into context
	enforce(SSL_CTX_use_PrivateKey_file(ctx,"../server.key",SSL_FILETYPE_PEM)==1,"Failed loading certificate file.");
	// Verify that cert and key match
	enforce(SSL_CTX_check_private_key(ctx),"Server certificate server.crt and key server.key does not match.");
	// Recommended to avoid SSLv2 & SSLv3

	enforce(SSL_CTX_set_min_proto_version(ctx,TLS1_3_VERSION),"Failed setting SSL min protocol version.");
	enforce(SSL_CTX_set_max_proto_version(ctx,TLS1_3_VERSION),"Failed setting SSL max protocol version.");

 	SSL_CTX_set_options(ctx, 
		SSL_OP_ALL| // Avoid some bugs
		SSL_OP_NO_SSLv2| // Avoid SSLv2
		SSL_OP_NO_SSLv3| // Avoid SSLv3
		//SSL_OP_ENABLE_KTLS| // Kernel tls optimization enabled when available on OS
		//SSL_OP_ENABLE_KTLS_TX_ZEROCOPY_SENDFILE | // optimization for sendfile over ktls
		SSL_OP_SERVER_PREFERENCE | // Server controls cipher, signature and curve
		SSL_OP_CLEANSE_PLAINTEXT | // Cleanse internal buffers 
		SSL_OP_DISABLE_TLSEXT_CA_NAMES // idk lol
	);

	// No changes to mode needed... 
	//SSL_CTX_set_mode();

	// Set session id context such that session resumption works. 
	enforce(SSL_CTX_set_session_id_context(ctx, (void *)cache_id, sizeof(cache_id))==1,"Failed setting session id context.");
	// Set session cache mode, this is also the default...
	SSL_CTX_set_session_cache_mode(ctx, SSL_SESS_CACHE_SERVER);
	// Set cache size (default 20k)
	SSL_CTX_sess_set_cache_size(ctx, 1024);
	// 1 Hour session timeout
	SSL_CTX_set_timeout(ctx,3600);

	// Don't verify clients 
	SSL_CTX_set_verify(ctx, SSL_VERIFY_NONE, NULL);

	// TLS1.3 configuration sourced from https://www.ncsc.gov.uk/guidance/using-tls-to-protect-data#tls13configuration
	enforce(SSL_CTX_set1_groups_list(ctx,"*X25519MLKEM768:SecP256r1MLKEM768:MLKEM768/SecP384r1MLKEM1024:MLKEM1024/*secp256r1:secp384r1")==1,"Failed set groups.");
    
	*ssl = SSL_new(ctx);
	enforce(*ssl!=NULL,"Failed ssl new.");
	// Auto setups a BIO and binds it to connectionFd
	enforce(SSL_set_fd(*ssl,connectionFd)==1,"Failed ssl set fd.");

	// Blocking accept, consider making this non blocking
	if(SSL_accept(*ssl)!=1){
		return E_SSL_ACCEPT_FAILED;
	}
	return 0;
}

// Serve standard error page.
void https_serve_error(SSL *ssl, astral_error_t const error){
	fprintf(stdout,"Served standard error page. Cause: %s\n",astralErrorStr[error]);
	//TODO : Evaluate strings at compile time rather than run time.
	char errorPageFallback[512];
	sprintf(errorPageFallback, ""
		"<!DOCTYPE HTML>\r\n"
		"<html>\r\n"
		"\t<h1>403 Forbidden</h1>\r\n"
		"<!html>\r\n\r\n"
	);
	char headerBuf[512];
	sprintf(headerBuf, ""
		"HTTP/1.0 200 OK\r\n"
		"Server: WebServer\r\n"
		"Content-Length: %u\r\n"
		"Content-Type: text/html\r\n\r\n"
	,strnlen(errorPageFallback,512));
	int sc1 = SSL_write(ssl,headerBuf,strnlen(headerBuf,512));
	int sc2 = SSL_write(ssl,errorPageFallback,strnlen(errorPageFallback,512));
	// TODO: Handle error instead of crashing
	enforce(sc1==strnlen(headerBuf,512), "Failed writing error header to ssl socket.");
	enforce(sc2==strnlen(errorPageFallback,512), "Failed writing error page to ssl socket.");
}


int https_serve_resource(SSL *ssl, astral_resource_t resource){
	BIO * bp = SSL_get_wbio(ssl);
	int fileFd = open(resource.filePath,O_RDONLY);
	enforce(fileFd!=-1,"Failed opening requested file.");
	unsigned int const headerBufSize = 512;
	char headerBuf[headerBufSize];
	int suc = construct_resource_response_header(headerBuf,resource);
	if(suc!=0){return suc;}
	int sc = SSL_write(ssl,headerBuf,strnlen(headerBuf,headerBufSize));
	// TODO: Handle error instead of crashing
	enforce(sc==strnlen(headerBuf,headerBufSize), "Failed writing to socket.");	
	unsigned int toSend = resource.size;

	// If ktls is available, favor sendfile... Not tested since its not
	// available on my os lol...
	if(BIO_get_ktls_send(*bp)){
		while(toSend>0){ //TODO: Test this on an OS with kTLS support
			int sc = SSL_sendfile(ssl,fileFd,0,resource.size,0);
			toSend -= sc;
		}
	} else{
		char dataBuffer[ASTRAL_READ_CHUNK_SIZE];
		
		// Send file data in chunks. Assume read and sslwrite is blocking
		// This needs to be changed if a non-blocking implementation is attempted.
		while(toSend > 0){
			// TODO: Optimize... A lot of waiting here.
			int rc = read(fileFd,dataBuffer,ASTRAL_READ_CHUNK_SIZE);
			int sc = SSL_write(ssl,dataBuffer,rc);
			enforce(rc==sc,"SSL didnt send everything you read.");
			toSend-=sc;
		}
	}
	return 0;
}

