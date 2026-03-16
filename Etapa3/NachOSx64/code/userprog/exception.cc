// exception.cc 
//	Entry point into the Nachos kernel from user programs.
//	There are two kinds of things that can cause control to
//	transfer back to here from user code:
//
//	syscall -- The user code explicitly requests to call a procedure
//	in the Nachos kernel.  Right now, the only function we support is
//	"Halt".
//
//	exceptions -- The user code does something that the CPU can't handle.
//	For instance, accessing memory that doesn't exist, arithmetic errors,
//	etc.  
//
//	Interrupts (which can also cause control to transfer from user
//	code into the Nachos kernel) are handled elsewhere.
//
// For now, this only handles the Halt() system call.
// Everything else core dumps.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "syscall.h"
#include "nachostabla.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

void returnFromSystemCall() {
   machine->WriteRegister(PrevPCReg, machine->ReadRegister(PCReg));
   machine->WriteRegister(PCReg, machine->ReadRegister(NextPCReg));
   machine->WriteRegister(NextPCReg, machine->ReadRegister(NextPCReg) + 4);
}

/*
 *  System call interface: Halt()
 */
void NachOS_Halt() {		// System call 0

	DEBUG('a', "Shutdown, initiated by user program.\n");
   	interrupt->Halt();

}


/*
 *  System call interface: void Exit( int )
 */
void NachOS_Exit() {		// System call 1
   DEBUG('u', "Exit system call\n");	// Información para debug
   currentThread->Finish();	// Current thread is finishing
}


/*
 *  System call interface: SpaceId Exec( char * )
 */
void NachOS_Exec() {		// System call 2
}


/*
 *  System call interface: int Join( SpaceId )
 */
void NachOS_Join() {		// System call 3
}


/*
 *  System call interface: void Create( char * )
 */
void NachOS_Create() {		// System call 4
}


/*
 *  System call interface: OpenFileId Open( char * )
 */
void NachOS_Open() {		// System call 5
   DEBUG('p', "Entrando a Open\n");

   int addr = machine->ReadRegister(4);
   char filename[128];

   // Leer nombre de archivo desde memoria del usuario
   for (int i = 0; i < 127; i++) {
      int value;
      if (!machine->ReadMem(addr + i, 1, &value)) {
         DEBUG('p', "Error leyendo nombre del archivo desde memoria\n");
         machine->WriteRegister(2, -1);
         returnFromSystemCall();
         return;
      }
      filename[i] = (char)value;
      if (filename[i] == '\0') break;
   }

   int unixFD = OpenForReadWrite(filename, false);
   if (unixFD == -1) {
      DEBUG('p', "Fallo al abrir archivo %s\n", filename);
      machine->WriteRegister(2, -1);
      returnFromSystemCall();
      return;
   }

   int nachosFD = openFilesTable->Open(unixFD);
   DEBUG('p', "Archivo %s abierto, descriptor NachOS: %d, UNIX: %d\n", filename, nachosFD, unixFD);
   machine->WriteRegister(2, nachosFD);
   returnFromSystemCall();
}


/*
 *  System call interface: OpenFileId Write( char *, int, OpenFileId )
 */
void NachOS_Write() {		// System call 6
   DEBUG('p', "Entrando a Write\n");

   int userAddr = machine->ReadRegister(4); // Dirección del buffer en el programa de usuario
   int size = machine->ReadRegister(5);     // Cantidad de bytes a escribir
   int fd = machine->ReadRegister(6);       // Descriptor NachOS

   if (!openFilesTable->isOpened(fd)) {
      DEBUG('p', "Descriptor de archivo no válido: %d\n", fd);
      machine->WriteRegister(2, -1);
      returnFromSystemCall();
      return;
   }

   int unixFD = openFilesTable->getUnixHandle(fd);
   if (unixFD < 0) {
      DEBUG('p', "Error: No se pudo obtener el descriptor UNIX para FD NachOS %d\n", fd);
      machine->WriteRegister(2, -1);
      returnFromSystemCall();
      return;
   }

   char *buffer = new char[size];
   /*for (int i = 0; i < size; ++i) {
      int val;
      if (!machine->ReadMem(userAddr + i, 1, &val)) {
         DEBUG('p', "Error leyendo byte %d desde memoria de usuario\n", i);
         delete[] buffer;
         machine->WriteRegister(2, -1);
         returnFromSystemCall();
         return;
      }
      buffer[i] = (char)val;
   }*/

   for (int i = 0; i < size; i++) {
      int val;
      bool success = false;
      while (!success) {
          success = machine->ReadMem(userAddr + i, 1, &val);
      }
      buffer[i] = (char) val;
  }
  

  if (fd == ConsoleOutput) {
      // Cambiar la escritura carácter por carácter por una escritura directa
      int consoleWritten = write(1, buffer, size); // 1 es el file descriptor de stdout
      if (consoleWritten < 0) {
         DEBUG('p', "Falló write() a consola\n");
         machine->WriteRegister(2, -1);
      } else {
         machine->WriteRegister(2, consoleWritten);
      }
   } else {
      int written = write(unixFD, buffer, size);
      if (written < 0) {
          DEBUG('p', "Falló write() en UNIX FD %d\n", unixFD);
          machine->WriteRegister(2, -1);
      } else {
          DEBUG('p', "Se escribieron %d bytes a UNIX FD %d desde NachOS FD %d\n", written, unixFD, fd);
          machine->WriteRegister(2, written);
      }
   }

   delete[] buffer;
   returnFromSystemCall();
}


/*
 *  System call interface: OpenFileId Read( char *, int, OpenFileId )
 */
void NachOS_Read() {		// System call 7
   DEBUG('p', "Entrando a Read\n");

   int userAddr = machine->ReadRegister(4); // dirección del buffer en el user space
   int size     = machine->ReadRegister(5);
   int fd       = machine->ReadRegister(6);

   if (!openFilesTable->isOpened(fd)) {
      DEBUG('p', "Archivo no abierto: %d\n", fd);
      machine->WriteRegister(2, -1);
      returnFromSystemCall();
      return;
   }

   int unixFD = openFilesTable->getUnixHandle(fd);
   char* kernelBuffer = new char[size];

   int bytesRead = read(unixFD, kernelBuffer, size);
   if (bytesRead < 0) {
      DEBUG('p', "Error al leer del FD UNIX %d\n", unixFD);
      machine->WriteRegister(2, -1);
      delete[] kernelBuffer;
      returnFromSystemCall();
      return;
   }

   DEBUG('p', "Leídos %d bytes desde UNIX FD %d\n", bytesRead, unixFD);

   /*for (int i = 0; i < bytesRead; i++) {
      bool ok = machine->WriteMem(userAddr + i, 1, kernelBuffer[i]);
      if (!ok) {
         DEBUG('p', "Error: No se pudo escribir en la dirección %d\n", userAddr + i);
         machine->WriteRegister(2, -1);
         delete[] kernelBuffer;
         returnFromSystemCall();
         return;
      }
   }*/

   for (int i = 0; i < bytesRead; ++i) {
      bool success = false;
      while (!success) {
          success = machine->WriteMem(userAddr + i, 1, (int)(kernelBuffer[i]));
      }
  }

   machine->WriteRegister(2, bytesRead);
   delete[] kernelBuffer;
   returnFromSystemCall();
}


/*
 *  System call interface: void Close( OpenFileId )
 */
void NachOS_Close() {		// System call 8
}

void NachosForkThread( void * p ) { // for 64 bits version

   AddrSpace *space;

   space = currentThread->space;
   space->InitRegisters();             // set the initial register values
   space->RestoreState();              // load page table register

// Set the return address for this thread to the same as the main thread
// This will lead this thread to call the exit system call and finish
   machine->WriteRegister( RetAddrReg, 4 );

   machine->WriteRegister( PCReg, (long) p );
   machine->WriteRegister( NextPCReg, (long) p + 4 );

   machine->Run();                     // jump to the user progam
   ASSERT(false);

}
/*
 *  System call interface: void Fork( void (*func)() )
 */
void NachOS_Fork() {		// System call 9
   DEBUG( 'u', "Entering Fork System call\n" );
	// We need to create a new kernel thread to execute the user thread
	Thread * newT = new Thread( "child to execute Fork code" );

	// We need to share the Open File Table structure with this new child

	// Child and father will also share the same address space, except for the stack
	// Text, init data and uninit data are shared, a new stack area must be created
	// for the new child
	// We suggest the use of a new constructor in AddrSpace class,
	// This new constructor will copy the shared segments (space variable) from currentThread, passed
	// as a parameter, and create a new stack for the new child
	newT->space = new AddrSpace( currentThread->space );

	// We (kernel)-Fork to a new method to execute the child code
	// Pass the user routine address, now in register 4, as a parameter
	// Note: in 64 bits register 4 need to be casted to (void *)
   newT->Fork(NachosForkThread, (void *)(long)machine->ReadRegister(4));

	returnFromSystemCall();	// This adjust the PrevPC, PC, and NextPC registers

	DEBUG( 'u', "Exiting Fork System call\n" );
}	// Kernel_Fork


/*
 *  System call interface: void Yield()
 */
void NachOS_Yield() {		// System call 10
}


/*
 *  System call interface: Sem_t SemCreate( int )
 */
void NachOS_SemCreate() {		// System call 11
}


/*
 *  System call interface: int SemDestroy( Sem_t )
 */
void NachOS_SemDestroy() {		// System call 12
}


/*
 *  System call interface: int SemSignal( Sem_t )
 */
void NachOS_SemSignal() {		// System call 13
}


/*
 *  System call interface: int SemWait( Sem_t )
 */
void NachOS_SemWait() {		// System call 14
}


/*
 *  System call interface: Lock_t LockCreate( int )
 */
void NachOS_LockCreate() {		// System call 15
}


/*
 *  System call interface: int LockDestroy( Lock_t )
 */
void NachOS_LockDestroy() {		// System call 16
}


/*
 *  System call interface: int LockAcquire( Lock_t )
 */
void NachOS_LockAcquire() {		// System call 17
}


/*
 *  System call interface: int LockRelease( Lock_t )
 */
void NachOS_LockRelease() {		// System call 18
}


/*
 *  System call interface: Cond_t LockCreate( int )
 */
void NachOS_CondCreate() {		// System call 19
}


/*
 *  System call interface: int CondDestroy( Cond_t )
 */
void NachOS_CondDestroy() {		// System call 20
}


/*
 *  System call interface: int CondSignal( Cond_t )
 */
void NachOS_CondSignal() {		// System call 21
}


/*
 *  System call interface: int CondWait( Cond_t )
 */
void NachOS_CondWait() {		// System call 22
}


/*
 *  System call interface: int CondBroadcast( Cond_t )
 */
void NachOS_CondBroadcast() {		// System call 23
}


/*
 *  System call interface: Socket_t Socket( int, int )
 */
void NachOS_Socket() {			// System call 30
   int family = machine->ReadRegister(4); // AF_INET_NachOS
   int type   = machine->ReadRegister(5); // SOCK_STREAM_NachOS

   int realFamily = (family == AF_INET_NachOS) ? AF_INET :
                  (family == AF_INET6_NachOS) ? AF_INET6 : -1;

   int realType = (type == SOCK_STREAM_NachOS) ? SOCK_STREAM :
                  (type == SOCK_DGRAM_NachOS) ? SOCK_DGRAM : -1;

   if (realFamily == -1 || realType == -1) {
      machine->WriteRegister(2, -1);
      return;
   }

   int unixFD = socket(realFamily, realType, 0);
   if (unixFD < 0) {
      DEBUG('p', "socket() falló\n");
      machine->WriteRegister(2, -1);
      return;
   }

   // Registrar en la tabla de NachOS
   int nachosFD = openFilesTable->Open(unixFD);
   if (nachosFD < 0) {
      DEBUG('p', "OpenFilesTable no pudo registrar el socket\n");
      close(unixFD);
      machine->WriteRegister(2, -1);
      return;
   }

   DEBUG('p', "Socket creado: UNIX FD %d → NachOS FD %d\n", unixFD, nachosFD);
   machine->WriteRegister(2, nachosFD);
}


/*
 *  System call interface: Socket_t Connect( char *, int )
 */
void NachOS_Connect() {		// System call 31
   DEBUG('p', "Entrando a NachOS_Connect\n");

   int nachosFD = machine->ReadRegister(4);
   int ipPtr    = machine->ReadRegister(5);
   int port     = machine->ReadRegister(6);

   int unixFD = openFilesTable->getUnixHandle(nachosFD);
   if (unixFD < 0) {
      DEBUG('p', "FD NachOS inválido: %d\n", nachosFD);
      machine->WriteRegister(2, -1);
      return;
   }

   char ipStr[64];
   for (int i = 0; i < 63; i++) {
      int ch;
      if (!machine->ReadMem(ipPtr + i, 1, &ch)) {
         DEBUG('p', "Fallo leyendo IP en dirección %d\n", ipPtr + i);
         machine->WriteRegister(2, -1);
         return;
      }
      ipStr[i] = (char)ch;
      if (ipStr[i] == '\0') break;
   }
   ipStr[63] = '\0';

   struct sockaddr_in serverAddr;
   serverAddr.sin_family = AF_INET;
   serverAddr.sin_port = htons(port);

   if (inet_pton(AF_INET, ipStr, &serverAddr.sin_addr) <= 0) {
      DEBUG('p', "inet_pton falló: IP inválida '%s'\n", ipStr);
      machine->WriteRegister(2, -1);
      return;
   }

   int result = connect(unixFD, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
   if (result < 0) {
      DEBUG('p', "Falló connect() al servidor\n");
      machine->WriteRegister(2, -1);
   } else {
      DEBUG('p', "Conectado exitosamente a %s:%d\n", ipStr, port);
      machine->WriteRegister(2, 0);
   }
}


/*
 *  System call interface: int Bind( Socket_t, int )
 */
void NachOS_Bind() {		// System call 32
}


/*
 *  System call interface: int Listen( Socket_t, int )
 */
void NachOS_Listen() {		// System call 33
}


/*
 *  System call interface: int Accept( Socket_t )
 */
void NachOS_Accept() {		// System call 34
}


/*
 *  System call interface: int Shutdown( Socket_t, int )
 */
void NachOS_Shutdown() {	// System call 25
}


//----------------------------------------------------------------------
// ExceptionHandler
// 	Entry point into the Nachos kernel.  Called when a user program
//	is executing, and either does a syscall, or generates an addressing
//	or arithmetic exception.
//
// 	For system calls, the following is the calling convention:
//
// 	system call code -- r2
//		arg1 -- r4
//		arg2 -- r5
//		arg3 -- r6
//		arg4 -- r7
//
//	The result of the system call, if any, must be put back into r2. 
//
// And don't forget to increment the pc before returning. (Or else you'll
// loop making the same system call forever!
//
//	"which" is the kind of exception.  The list of possible exceptions 
//	are in machine.h.
//----------------------------------------------------------------------

void
ExceptionHandler(ExceptionType which)
{
   int type = machine->ReadRegister(2);

   switch ( which ) {

      case SyscallException:
         switch ( type ) {
            case SC_Halt:		// System call # 0
               NachOS_Halt();
               break;
            case SC_Exit:		// System call # 1
               NachOS_Exit();
               break;
            case SC_Exec:		// System call # 2
               NachOS_Exec();
               break;
            case SC_Join:		// System call # 3
               NachOS_Join();
               break;

            case SC_Create:		// System call # 4
               NachOS_Create();
               break;
            case SC_Open:		// System call # 5
               NachOS_Open();
               break;
            case SC_Read:		// System call # 6
               NachOS_Read();
               break;
            case SC_Write:		// System call # 7
               NachOS_Write();
               break;
            case SC_Close:		// System call # 8
               NachOS_Close();
               break;

            case SC_Fork:		// System call # 9
               NachOS_Fork();
               break;
            case SC_Yield:		// System call # 10
               NachOS_Yield();
               break;

            case SC_SemCreate:         // System call # 11
               NachOS_SemCreate();
               break;
            case SC_SemDestroy:        // System call # 12
               NachOS_SemDestroy();
               break;
            case SC_SemSignal:         // System call # 13
               NachOS_SemSignal();
               break;
            case SC_SemWait:           // System call # 14
               NachOS_SemWait();
               break;

            case SC_LckCreate:         // System call # 15
               NachOS_LockCreate();
               break;
            case SC_LckDestroy:        // System call # 16
               NachOS_LockDestroy();
               break;
            case SC_LckAcquire:         // System call # 17
               NachOS_LockAcquire();
               break;
            case SC_LckRelease:           // System call # 18
               NachOS_LockRelease();
               break;

            case SC_CondCreate:         // System call # 19
               NachOS_CondCreate();
               break;
            case SC_CondDestroy:        // System call # 20
               NachOS_CondDestroy();
               break;
            case SC_CondSignal:         // System call # 21
               NachOS_CondSignal();
               break;
            case SC_CondWait:           // System call # 22
               NachOS_CondWait();
               break;
            case SC_CondBroadcast:           // System call # 23
               NachOS_CondBroadcast();
               break;

            case SC_Socket:	// System call # 30
		NachOS_Socket();
               break;
            case SC_Connect:	// System call # 31
		NachOS_Connect();
               break;
            case SC_Bind:	// System call # 32
		NachOS_Bind();
               break;
            case SC_Listen:	// System call # 33
		NachOS_Listen();
               break;
            case SC_Accept:	// System call # 32
		NachOS_Accept();
               break;
            case SC_Shutdown:	// System call # 33
		NachOS_Shutdown();
               break;

            default:
               printf("Unexpected syscall exception %d\n", type );
               ASSERT( false );
               break;
         }
         break;

      case PageFaultException: {
         break;
      }

      case ReadOnlyException:
         printf( "Read Only exception (%d)\n", which );
         ASSERT( false );
         break;

      case BusErrorException:
         printf( "Bus error exception (%d)\n", which );
         ASSERT( false );
         break;

      case AddressErrorException:
         printf( "Address error exception (%d)\n", which );
         ASSERT( false );
         break;

      case OverflowException:
         printf( "Overflow exception (%d)\n", which );
         ASSERT( false );
         break;

      case IllegalInstrException:
         printf( "Ilegal instruction exception (%d)\n", which );
         ASSERT( false );
         break;

      default:
         printf( "Unexpected exception %d\n", which );
         ASSERT( false );
         break;
    }
    returnFromSystemCall();
}
