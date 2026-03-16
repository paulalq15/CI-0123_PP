#ifndef VSocket_h
#define VSocket_h
#include <cstddef>
 
class VSocket {
   public:
      void BuildSocket( char, bool = false );
      ~VSocket();
      void Close();
      int Bind( int );

// Virtual methods
      virtual int MakeConnection( const char *, int ) = 0;
      virtual int MakeConnection( const char *, const char * ) = 0;   
      virtual size_t Read( void *, size_t ) = 0;
      virtual size_t Write( const void *, size_t ) = 0;
      virtual size_t Write( const char * ) = 0;

// Server methods
      virtual int Listen(int backlog = 5) = 0;
      virtual VSocket* Accept() = 0;
      void ReusePort();

// UDP methods
      size_t sendTo( const void *, size_t, void * );
      size_t recvFrom( void *, size_t, void * );

   protected:
      int EstablishConnection( const char *, int );
      int EstablishConnection( const char *, const char * );
      int idSocket;   // Socket identifier
      bool IPv6;      // Is IPv6 socket?
      int port;       // Socket associated port
      char type;      // Socket type (datagram, stream, etc.)
        
};

#endif // VSocket_h