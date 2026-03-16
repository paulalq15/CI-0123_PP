#include <sys/socket.h>
#include <arpa/inet.h>		// ntohs, htons
#include <stdexcept>            // runtime_error
#include <cstring>		// memset
#include <netdb.h>			// getaddrinfo, freeaddrinfo
#include <unistd.h>			// close
#include <iostream>		// cerr
#include "VSocket.h"


/**
  *  Class creator (constructor)
  *     use Unix socket system call
  *
  *  @param     char t: socket type to define
  *     's' for stream
  *     'd' for datagram
  *  @param     bool ipv6: if we need a IPv6 socket
  *
 **/
void VSocket::BuildSocket( char t, bool IPv6 ){

   if(t != 's' && t != 'd'){
      throw std::runtime_error( "VSocket::BuildSocket, invalid socket type" );
   }

   int domain = (IPv6) ? AF_INET6 : AF_INET;
   int type = (t == 's') ? SOCK_STREAM : SOCK_DGRAM;

   this->idSocket = socket( domain, type, 0 );

   if ( -1 == this->idSocket ) {
      throw std::runtime_error( "VSocket::BuildSocket, error creating socket" );
   }

   this->IPv6 = IPv6;
   this->type = type;

}


/**
  * Class destructor
  *
 **/
VSocket::~VSocket() {

   this->Close();

}


/**
  * Close method
  *    use Unix close system call (once opened a socket is managed like a file in Unix)
  *
 **/
void VSocket::Close(){
   
   if (idSocket == -1) return;

   close(idSocket);
   idSocket = -1;

}


/**
  * EstablishConnection method
  *   use "connect" Unix system call
  *
  * @param      char * host: host address in dot notation, example "10.84.166.62"
  * @param      int port: process address, example 80
  *
 **/
int VSocket::EstablishConnection( const char * hostip, int port ) {
   //int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);

   int st;

   std::cerr << "Trying to connect to: " << hostip << " on port " << port << std::endl;

   if (IPv6) {
      // Para IPv6
      struct sockaddr_in6  host6;
      struct sockaddr * ha;

      memset( &host6, 0, sizeof( host6 ) );
      host6.sin6_family = AF_INET6;
      st = inet_pton( AF_INET6, hostip, &host6.sin6_addr );
      if ( 0 <= st ) {	// 0 means invalid address, -1 means address error
         throw std::runtime_error( "Socket::Connect( const char *, int ) [inet_pton]" );
      }
      host6.sin6_port = htons( port );
      ha = (struct sockaddr *) &host6;
      st = connect( this->idSocket, ha, sizeof( host6 ) );
      if ( -1 == st ) {
         throw std::runtime_error( "Socket::Connect( const char *, int ) [connect]" );
      }

   } else {
      // Para IPv4
      struct sockaddr_in  host4;
      memset( (char *) &host4, 0, sizeof( host4 ) );
      host4.sin_family = AF_INET;
      st = inet_pton( AF_INET, hostip, &host4.sin_addr );
      if ( st <= 0 ) {
         throw std::runtime_error( "VSocket::DoConnect, inet_pton" );
      }
      host4.sin_port = htons( port );
      st = connect( idSocket, (sockaddr *) &host4, sizeof( host4 ) );
      if ( -1 == st ) {
         throw std::runtime_error( "VSocket::DoConnect, connect" );
      }
   }

   return 0;
}


/**
  * EstablishConnection method
  *   use "connect" Unix system call
  *
  * @param      char * host: host address in dns notation, example "os.ecci.ucr.ac.cr"
  * @param      char * service: process address, example "http"
  *
 **/
int VSocket::EstablishConnection( const char *host, const char *service ) {

   int st;
   struct addrinfo hints, *result, *rp;

   memset(&hints, 0, sizeof(struct addrinfo));
   hints.ai_family = AF_UNSPEC;    /* Allow IPv4 or IPv6 */
   hints.ai_socktype = SOCK_STREAM; /* Stream socket */
   hints.ai_flags = 0;
   hints.ai_protocol = 0;          /* Any protocol */

   st = getaddrinfo( host, service, &hints, &result );

   for ( rp = result; rp; rp = rp->ai_next ) {
      st = connect( idSocket, rp->ai_addr, rp->ai_addrlen );
      if ( 0 == st ) {
         break;
      }
      else {
         perror("error to connect");
         close(idSocket);
      }
      
   }

   freeaddrinfo( result );
   return 0;
}


/**
  * Bind method
  *    use "bind" Unix system call (man 3 bind) (server mode)
  *
  * @param      int port: bind a unamed socket to a port defined in sockaddr structure
  *
  *  Links the calling process to a service at port
  *
 **/
int VSocket::Bind( int port ) {
   struct sockaddr_in host4;
   host4.sin_family = AF_INET;
   host4.sin_addr.s_addr = htonl( INADDR_ANY );
   host4.sin_port = htons( port );
   memset(host4.sin_zero, '\0', sizeof (host4.sin_zero));
   if ( -1 == bind(this->idSocket, (struct sockaddr *) &host4, sizeof( host4 ) ) ) {
      throw std::runtime_error( "VSocket::Bind" );
   }
   return 0;
}


/**
  *  sendTo method
  *
  *  @param	const void * buffer: data to send
  *  @param	size_t size data size to send
  *  @param	void * addr address to send data
  *
  *  Send data to another network point (addr) without connection (Datagram)
  *
  * ssize_t sendto(int sockfd, const void buf[.len], size_t len, int flags,
                      const struct sockaddr *dest_addr, socklen_t addrlen);
 **/
size_t VSocket::sendTo( const void * buffer, size_t size, void * addr ) {
   struct sockaddr_in *dest = (struct sockaddr_in *)addr;
   socklen_t dest_len = sizeof(struct sockaddr_in);

   ssize_t sent_bytes = sendto(this->idSocket, buffer, size, 0, (struct sockaddr*)dest, dest_len);
   if (sent_bytes == -1) {
      perror("sendTo error");
      throw std::runtime_error("VSocket::sendTo");
   }

   return static_cast<size_t>(sent_bytes);
}


/**
  *  recvFrom method
  *
  *  @param	const void * buffer: data to send
  *  @param	size_t size data size to send
  *  @param	void * addr address to receive from data
  *
  *  @return	size_t bytes received
  *
  *  Receive data from another network point (addr) without connection (Datagram)
  * 
  * ssize_t recvfrom(int sockfd, void buf[restrict .len], size_t len,
                        int flags,
                        struct sockaddr *_Nullable restrict src_addr,
                        socklen_t *_Nullable restrict addrlen);
  *
 **/
size_t VSocket::recvFrom( void * buffer, size_t size, void * addr ) {
   struct sockaddr_in *source = (struct sockaddr_in *)addr;
   socklen_t len = sizeof(struct sockaddr_in);

   ssize_t received_bytes = recvfrom(this->idSocket, buffer, size, 0, (struct sockaddr*)source, &len);
   if (received_bytes == -1) {
      perror("RecvFrom error");
      throw std::runtime_error("VSocket::recvFrom");
   }
   return static_cast<size_t>(received_bytes);
}

/**
 * Makes the port available immediately after closing it, bypasing the lock so we can restart the server quicly, must be called before Bind()
 * 
 * @throws std::runtime_error if the system call fails
 *
 */
void VSocket::ReusePort() {
   const int reuse = 1;
   if (setsockopt(idSocket, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
       throw std::runtime_error("VSocket::ReusePort failed");
   }
}