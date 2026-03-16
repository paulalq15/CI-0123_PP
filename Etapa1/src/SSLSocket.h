#ifndef SSLSocket_h
#define SSLSocket_h

#include "VSocket.h"
#include <cstddef>
#include <openssl/ssl.h>


class SSLSocket : public VSocket {

   public:
      SSLSocket( bool IPv6 = false ); // Not possible to create with UDP, client constructor
      SSLSocket( const char*, const char*, bool = false ); // For server connections
      SSLSocket( int idSocket, SSL_CTX* sharedContext); // For intermediate servers
      ~SSLSocket();
      int MakeConnection(const char *, int) override;
      int MakeConnection(const char *, const char *) override;
      size_t Write( const char * );
      size_t Write( const void *, size_t );
      size_t Read( void *, size_t );
      void ShowCerts();
      const char * GetCipher();

// Server methods
      int Listen(int backlog = 5) override;
      SSLSocket* Accept() override;

   private:
      void Init( bool = false );	// Defaults to create a client context, true if server context needed
      void InitContext( bool );
      void LoadCertificates( const char *, const char * );

// Instance variables      
      void * SSLContext; // SSL context
      void * SSLStruct; // SSL BIO (Basic Input/Output)

};

#endif