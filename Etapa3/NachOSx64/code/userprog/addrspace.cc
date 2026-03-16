// addrspace.cc 
//	Routines to manage address spaces (executing user programs).
//
//	In order to run a user program, you must:
//
//	1. link with the -N -T 0 option 
//	2. run coff2noff to convert the object file to Nachos format
//		(Nachos object code format is essentially just a simpler
//		version of the UNIX executable object code format)
//	3. load the NOFF file into the Nachos file system
//		(if you haven't implemented the file system yet, you
//		don't need to do this last step)
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

//test with ./nachos -x ../test/addrspacetest

#include "copyright.h"
#include "system.h"
#include "addrspace.h"
#include "noff.h"

//----------------------------------------------------------------------
// SwapHeader
// 	Do little endian to big endian conversion on the bytes in the 
//	object file header, in case the file was generated on a little
//	endian machine, and we're now running on a big endian machine.
//----------------------------------------------------------------------

static void 
SwapHeader (NoffHeader *noffH)
{
	noffH->noffMagic = WordToHost(noffH->noffMagic);
	noffH->code.size = WordToHost(noffH->code.size);
	noffH->code.virtualAddr = WordToHost(noffH->code.virtualAddr);
	noffH->code.inFileAddr = WordToHost(noffH->code.inFileAddr);
	noffH->initData.size = WordToHost(noffH->initData.size);
	noffH->initData.virtualAddr = WordToHost(noffH->initData.virtualAddr);
	noffH->initData.inFileAddr = WordToHost(noffH->initData.inFileAddr);
	noffH->uninitData.size = WordToHost(noffH->uninitData.size);
	noffH->uninitData.virtualAddr = WordToHost(noffH->uninitData.virtualAddr);
	noffH->uninitData.inFileAddr = WordToHost(noffH->uninitData.inFileAddr);
}

//----------------------------------------------------------------------
// AddrSpace::AddrSpace
// 	Create an address space to run a user program.
//	Load the program from a file "executable", and set everything
//	up so that we can start executing user instructions.
//
//	Assumes that the object code file is in NOFF format.
//
//	First, set up the translation from program memory to physical 
//	memory.  For now, this is really simple (1:1), since we are
//	only uniprogramming, and we have a single unsegmented page table
//
//	"executable" is the file containing the object code to load into memory
//----------------------------------------------------------------------

AddrSpace::AddrSpace(OpenFile *executable)
{
    NoffHeader noffH;
    unsigned int i, size;

    //se lee el encabezado (NoffHeader)
    executable->ReadAt((char *)&noffH, sizeof(noffH), 0);
    if ((noffH.noffMagic != NOFFMAGIC) && 
		(WordToHost(noffH.noffMagic) == NOFFMAGIC))
    	SwapHeader(&noffH);
    ASSERT(noffH.noffMagic == NOFFMAGIC);

    DEBUG('p', "Tamaño del archivo: %d\n", sizeof(noffH));
    DEBUG('p', "Numero magico (hex): 0x%x\n", noffH.noffMagic);

// how big is address space?
    size = noffH.code.size + noffH.initData.size + noffH.uninitData.size 
			+ UserStackSize;	// we need to increase the size
						// to leave room for the stack
    numPages = divRoundUp(size, PageSize);
    size = numPages * PageSize;

    DEBUG('p', "Numero de paginas: %d\n", numPages);
    DEBUG('p', "Numero fisico de paginas: %d\n", NumPhysPages);

    ASSERT(numPages <= NumPhysPages);		// check we're not trying
						// to run anything too big --
						// at least until we have
						// virtual memory

    /*
    DEBUG('p', "Tamaño del proceso: %d\n", size);
    DEBUG('p', "Tamaño del segment de código T: %d\n", noffH.code.size);
    DEBUG('p', "Tamaño del segment de datos inicializados D: %d\n", noffH.initData.size);
    DEBUG('p', "Tamaño del segment de datos no inicializados: %d\n", noffH.uninitData.size);
    DEBUG('p', "Tamaño del stack S: %d\n", UserStackSize);
    DEBUG('p', "Tamaño de la pagina: %d\n", PageSize);
    DEBUG('p', "Numero de paginas: %d\n", numPages);

    DEBUG('a', "Initializing address space, num pages %d, size %d\n", 
					numPages, size);
    */
    /*
    // Simular páginas ocupadas
    memoryBitMap->Mark(0);
    memoryBitMap->Mark(2);
    memoryBitMap->Mark(4);
    memoryBitMap->Mark(6);
    memoryBitMap->Mark(8);
    memoryBitMap->Mark(10);

    memoryBitMap->Clear(0);
    memoryBitMap->Clear(2);
    memoryBitMap->Clear(4);
    memoryBitMap->Clear(6);
    memoryBitMap->Clear(8);
    memoryBitMap->Clear(10);
    */
   
// first, set up the translation 
    pageTable = new TranslationEntry[numPages];
    for (i = 0; i < numPages; i++) {
        memoryLock->Acquire();
        int freePage = memoryBitMap->Find();
        memoryLock->Release();
        ASSERT(freePage != -1);

        pageTable[i].virtualPage = i;	// for now, virtual page # = phys page #
        pageTable[i].physicalPage = freePage;
        pageTable[i].valid = true;
        pageTable[i].use = false;
        pageTable[i].dirty = false;
        pageTable[i].readOnly = false;  // if the code segment was entirely on 
					// a separate page, we could set its 
					// pages to be read-only
    }
    
// zero out the entire address space, to zero the unitialized data segment 
// and the stack segment
    bzero(machine->mainMemory, size);
    int j;
// then, copy in the code and data segments into memory
/*
    if (noffH.code.size > 0) {
        char *buffer = new char[noffH.code.size];
        // se lee el código del ejecutable a un buffer temporal
        executable->ReadAt(buffer, noffH.code.size, noffH.code.inFileAddr);

        for (int j = 0; j < noffH.code.size; ++j) {
            int virtualAddr = noffH.code.virtualAddr + j;
            int virtualPage = virtualAddr / PageSize;
            int offset = virtualAddr % PageSize;
            int physicalPage = pageTable[virtualPage].physicalPage;
            int physicalAddr = physicalPage * PageSize + offset;
        
            machine->mainMemory[physicalAddr] = buffer[j];
        }        

        delete[] buffer;
    }
*/
    //pagina por pagina
    if (noffH.code.size > 0) {
        unsigned int codeSize = noffH.code.size;
        int codeVirtAddr = noffH.code.virtualAddr;
        int codeFileOffset = noffH.code.inFileAddr;
        for (i = 0; i < codeSize; i += PageSize) {
            int bytesToRead = (codeSize - i) < PageSize ? (codeSize - i) : PageSize;
            char buffer[PageSize];
    
            executable->ReadAt(buffer, bytesToRead, codeFileOffset + i);
            
            for (j = 0; j < bytesToRead; j++) {
                int virtualAddr = codeVirtAddr + i + j;
                int virtualPage = virtualAddr / PageSize;
                int offset = virtualAddr % PageSize;
                int physicalPage = pageTable[virtualPage].physicalPage;
                int physicalAddr = physicalPage * PageSize + offset;
    
                machine->mainMemory[physicalAddr] = buffer[j];
            }
        }
    }    
    /*
    if (noffH.initData.size > 0) {
        char *buffer = new char[noffH.initData.size];
        // se lee la sección de datos inicializados
        executable->ReadAt(buffer, noffH.initData.size, noffH.initData.inFileAddr);
        for (int j = 0; j < noffH.initData.size; ++j) {
            int virtualAddr = noffH.initData.virtualAddr + j;
            int virtualPage = virtualAddr / PageSize;
            int offset = virtualAddr % PageSize;
            int physicalPage = pageTable[virtualPage].physicalPage;
            int physicalAddr = physicalPage * PageSize + offset;
        
            machine->mainMemory[physicalAddr] = buffer[j];
        }        

        delete[] buffer;
    }
    */
    //pagina por pagina
    if (noffH.initData.size > 0) {
        unsigned int dataSize = noffH.initData.size;
        int dataVirtAddr = noffH.initData.virtualAddr;
        int dataFileOffset = noffH.initData.inFileAddr;
        for (i = 0; i < dataSize; i += PageSize) {
            int bytesToRead = (dataSize - i) < PageSize ? (dataSize - i) : PageSize;
            char buffer[PageSize];
    
            executable->ReadAt(buffer, bytesToRead, dataFileOffset + i);
    
            for (j = 0; j < bytesToRead; j++) {
                int virtualAddr = dataVirtAddr + i + j;
                int virtualPage = virtualAddr / PageSize;
                int offset = virtualAddr % PageSize;
                int physicalPage = pageTable[virtualPage].physicalPage;
                int physicalAddr = physicalPage * PageSize + offset;
    
                machine->mainMemory[physicalAddr] = buffer[j];
            }
        }
    }
    
}

//----------------------------------------------------------------------
// AddrSpace::~AddrSpace
// 	Dealloate an address space.  Nothing for now!
//----------------------------------------------------------------------

AddrSpace::AddrSpace(AddrSpace *parent) {
    DEBUG('p', "Creando AddrSpace hijo a partir del padre\n");

    numPages = parent->numPages;
    pageTable = new TranslationEntry[numPages];

    for (unsigned int i = 0; i < numPages; i++) {
        memoryLock->Acquire();
        int freePage = memoryBitMap->Find();
        memoryLock->Release();

        ASSERT(freePage != -1);  // verificar que hay memoria disponible

        pageTable[i].virtualPage = i;
        pageTable[i].physicalPage = freePage;
        pageTable[i].valid = true;
        pageTable[i].use = false;
        pageTable[i].dirty = false;
        pageTable[i].readOnly = false;

        int vpn = i;
        int parentPPN = parent->pageTable[vpn].physicalPage;
        int childPPN  = pageTable[vpn].physicalPage;

        // Determinar si es parte de la pila
        unsigned int stackPages = divRoundUp(UserStackSize, PageSize);
        bool isStack = ((unsigned int)vpn >= numPages - stackPages);


        if (!isStack) {
            DEBUG('p', "Copiando VPN %d: padre PPN %d → hijo PPN %d\n", vpn, parentPPN, childPPN);

            // Copiar contenido de la memoria principal del padre al hijo
            for (int j = 0; j < PageSize; j++) {
                int valor = (int)((unsigned char)machine->mainMemory[parentPPN * PageSize + j]);
                machine->mainMemory[childPPN * PageSize + j] = (char)valor;
            }
        } else {
            DEBUG('p', "No se copia VPN %d: es parte de la pila. PPN hijo %d inicializado en cero\n", vpn, childPPN);

            // Pila nueva, vacía
            bzero(&machine->mainMemory[childPPN * PageSize], PageSize);
        }
    }

    DEBUG('p', "AddrSpace hijo creado exitosamente con %d páginas\n", numPages);
}


AddrSpace::~AddrSpace()
{
    for (unsigned int i = 0; i < numPages; i++) {
        int ppn = pageTable[i].physicalPage;
    
        if (ppn < 0 || ppn >= NumPhysPages) {
            DEBUG('p', "Error: PPN inválido %d en la página virtual %d\n", ppn, i);
            continue; // prevenir crash por liberar una página inválida
        }
    
        memoryLock->Acquire();
    
        if (!memoryBitMap->Test(ppn)) {
            DEBUG('p', "Warning: intentando liberar página %d que ya estaba libre (posible doble liberación)\n", ppn);
        }
    
        memoryBitMap->Clear(ppn);
        DEBUG('p', "Liberando página física %d (VPN %d)\n", ppn, i);
    
        memoryLock->Release();
    }
    
    delete[] pageTable;    
    
}

//----------------------------------------------------------------------
// AddrSpace::InitRegisters
// 	Set the initial values for the user-level register set.
//
// 	We write these directly into the "machine" registers, so
//	that we can immediately jump to user code.  Note that these
//	will be saved/restored into the currentThread->userRegisters
//	when this thread is context switched out.
//----------------------------------------------------------------------

void
AddrSpace::InitRegisters()
{
    int i;

    for (i = 0; i < NumTotalRegs; i++)
	machine->WriteRegister(i, 0);

    // Initial program counter -- must be location of "Start"
    machine->WriteRegister(PCReg, 0);	

    // Need to also tell MIPS where next instruction is, because
    // of branch delay possibility
    machine->WriteRegister(NextPCReg, 4);

   // Set the stack register to the end of the address space, where we
   // allocated the stack; but subtract off a bit, to make sure we don't
   // accidentally reference off the end!
    machine->WriteRegister(StackReg, numPages * PageSize - 16);
    DEBUG('a', "Initializing stack register to %d\n", numPages * PageSize - 16);
}

//----------------------------------------------------------------------
// AddrSpace::SaveState
// 	On a context switch, save any machine state, specific
//	to this address space, that needs saving.
//
//	For now, nothing!
//----------------------------------------------------------------------

void AddrSpace::SaveState() 
{}

//----------------------------------------------------------------------
// AddrSpace::RestoreState
// 	On a context switch, restore the machine state so that
//	this address space can run.
//
//      For now, tell the machine where to find the page table.
//----------------------------------------------------------------------

void AddrSpace::RestoreState() 
{
    machine->pageTable = pageTable;
    machine->pageTableSize = numPages;
}
