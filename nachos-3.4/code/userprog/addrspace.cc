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

#include "copyright.h"
#include "system.h"
#include "addrspace.h"
#include "noff.h"
#ifdef HOST_SPARC
#include <strings.h>
#endif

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
// AddrSpace::AllocatePages
//	Build a page table of numPages entries and back every virtual page
//	with a free physical page from the MemoryManager.  Pages do NOT
//	have to be contiguous -- the page table hides that from the user
//	program.
//
//	If there is not enough free memory nothing is allocated and FALSE
//	is returned.
//----------------------------------------------------------------------

bool
AddrSpace::AllocatePages()
{
    unsigned int i;

    pageTable = NULL;

    // Check first so we never end up holding half of the pages we need.
    // (Kernel code is not preempted between this check and the getPage
    // calls below unless a thread blocks, which it does not here.)
    if (numPages > (unsigned int) memManager->getAvailable()) {
	DEBUG('a', "Not enough memory: need %d pages, %d free\n",
	      numPages, memManager->getAvailable());
	return FALSE;
    }

    pageTable = new TranslationEntry[numPages];
    for (i = 0; i < numPages; i++) {
	int physPage = memManager->getPage();
	ASSERT(physPage >= 0);			// we checked above

	pageTable[i].virtualPage = i;
	pageTable[i].physicalPage = physPage;
	pageTable[i].valid = TRUE;
	pageTable[i].use = FALSE;
	pageTable[i].dirty = FALSE;
	pageTable[i].readOnly = FALSE;	// if the code segment was entirely on 
					// a separate page, we could set its 
					// pages to be read-only
    }
    return TRUE;
}

//----------------------------------------------------------------------
// AddrSpace::AddrSpace
// 	Create an address space to run a user program.
//	Load the program from a file "executable", and set everything
//	up so that we can start executing user instructions.
//
//	Assumes that the object code file is in NOFF format.
//
//	Project 2: physical pages come from the MemoryManager, so the
//	program can live anywhere in memory next to other programs.  The
//	code and data are copied in with ReadFile(), which goes through
//	Translate() one page at a time.
//
//	If memory is full, IsValid() returns FALSE afterwards.
//
//	"executable" is the file containing the object code to load into memory
//----------------------------------------------------------------------

AddrSpace::AddrSpace(OpenFile *executable)
{
    NoffHeader noffH;
    unsigned int i, size;

    valid = FALSE;
    pageTable = NULL;
    numPages = 0;

    if (executable == NULL)
	return;

    if (executable->ReadAt((char *)&noffH, sizeof(noffH), 0)
	    != sizeof(noffH))
	return;

    if ((noffH.noffMagic != NOFFMAGIC) && 
		(WordToHost(noffH.noffMagic) == NOFFMAGIC))
    	SwapHeader(&noffH);
    if (noffH.noffMagic != NOFFMAGIC) {
	printf("AddrSpace: not a NOFF executable\n");
	return;
    }

    // reject corrupt headers (David)
    if (noffH.code.size < 0 || noffH.initData.size < 0 ||
	noffH.uninitData.size < 0 || noffH.code.virtualAddr < 0 ||
	noffH.initData.virtualAddr < 0 || noffH.uninitData.virtualAddr < 0)
	return;

// how big is address space?
    size = noffH.code.size + noffH.initData.size + noffH.uninitData.size 
			+ UserStackSize;	// we need to increase the size
						// to leave room for the stack
    numPages = divRoundUp(size, PageSize);
    if (numPages == 0 || numPages > NumPhysPages) {
	printf("Program too big: needs %d pages, machine has %d\n",
	       numPages, NumPhysPages);
	numPages = 0;
	return;
    }
    size = numPages * PageSize;

    DEBUG('a', "Initializing address space, num pages %d, size %d\n", 
					numPages, size);

    if (!AllocatePages()) {
	printf("Not enough memory to load program: needs %d pages, "
	       "only %d free\n", numPages, memManager->getAvailable());
	return;
    }

// zero out every physical page we got, to zero the uninitialized data
// segment and the stack segment (only OUR pages, not all of memory --
// other processes are living in the rest of it now)
    for (i = 0; i < numPages; i++)
	bzero(&(machine->mainMemory[pageTable[i].physicalPage * PageSize]),
	      PageSize);

// then, copy in the code and data segments into memory
    if (noffH.code.size > 0) {
        DEBUG('a', "Initializing code segment, at 0x%x, size %d\n", 
			noffH.code.virtualAddr, noffH.code.size);
        ReadFile(noffH.code.virtualAddr, executable,
		 noffH.code.size, noffH.code.inFileAddr);
    }
    if (noffH.initData.size > 0) {
        DEBUG('a', "Initializing data segment, at 0x%x, size %d\n", 
			noffH.initData.virtualAddr, noffH.initData.size);
        ReadFile(noffH.initData.virtualAddr, executable,
		 noffH.initData.size, noffH.initData.inFileAddr);
    }

    printf("Loaded Program: %d code | %d data | %d bss\n",
	   noffH.code.size, noffH.initData.size, noffH.uninitData.size);
    DEBUG('m', "Address space uses %d pages, %d pages left free\n",
	  numPages, memManager->getAvailable());

    valid = TRUE;
}

//----------------------------------------------------------------------
// AddrSpace::AddrSpace(AddrSpace *parentSpace)
//	Used by the Fork() system call.  Makes a new address space that
//	is the same size as "parentSpace", gets its own physical pages,
//	and copies the parent's memory into them page by page.  After
//	this the two processes have identical but SEPARATE memory --
//	writes by one are not seen by the other.
//
//	If memory is full, IsValid() returns FALSE afterwards.
//----------------------------------------------------------------------

AddrSpace::AddrSpace(AddrSpace *parentSpace)
{
    unsigned int i;

    valid = FALSE;
    numPages = parentSpace->numPages;

    if (!AllocatePages()) {
	printf("Not enough memory to fork: needs %d pages, only %d free\n",
	       numPages, memManager->getAvailable());
	numPages = 0;
	return;
    }

    for (i = 0; i < numPages; i++) {
	int parentPhys = parentSpace->pageTable[i].physicalPage;
	int childPhys = pageTable[i].physicalPage;

	bcopy(&(machine->mainMemory[parentPhys * PageSize]),
	      &(machine->mainMemory[childPhys * PageSize]), PageSize);

	pageTable[i].readOnly = parentSpace->pageTable[i].readOnly;
    }

    DEBUG('m', "Forked address space: %d pages copied, %d pages left free\n",
	  numPages, memManager->getAvailable());

    valid = TRUE;
}

//----------------------------------------------------------------------
// AddrSpace::~AddrSpace
// 	Deallocate an address space: give every physical page back to
//	the MemoryManager so other processes can use it.
//----------------------------------------------------------------------

AddrSpace::~AddrSpace()
{
    unsigned int i;

    if (pageTable != NULL) {
	// If the machine is still pointing at our page table, stop it
	// from pointing at freed memory.
	if (machine->pageTable == pageTable) {
	    machine->pageTable = NULL;
	    machine->pageTableSize = 0;
	}

	for (i = 0; i < numPages; i++)
	    if (pageTable[i].valid)
		memManager->clearPage(pageTable[i].physicalPage);
	delete [] pageTable;
	pageTable = NULL;
    }
}

//----------------------------------------------------------------------
// AddrSpace::IsValid
//	FALSE if the constructor failed (bad file or not enough memory).
//----------------------------------------------------------------------

bool
AddrSpace::IsValid() const
{
    return valid;
}

//----------------------------------------------------------------------
// AddrSpace::Translate
//	Convert a virtual address in this address space to a physical
//	address in machine->mainMemory, using our page table.
//
//	Returns FALSE (and leaves *physAddr alone) if the address is not
//	part of this address space.
//----------------------------------------------------------------------

bool
AddrSpace::Translate(int virtAddr, int *physAddr)
{
    if (virtAddr < 0 || pageTable == NULL)
	return FALSE;

    unsigned int vpn = (unsigned) virtAddr / PageSize;
    unsigned int offset = (unsigned) virtAddr % PageSize;

    if (vpn >= numPages || !pageTable[vpn].valid)
	return FALSE;

    *physAddr = pageTable[vpn].physicalPage * PageSize + offset;
    return TRUE;
}

//----------------------------------------------------------------------
// AddrSpace::ReadFile
//	Load "size" bytes from "file" (starting at byte "fileAddr") into
//	this address space starting at virtual address "virtAddr".
//
//	Because consecutive virtual pages may be in totally different
//	physical pages, we read the data into a kernel buffer first and
//	then copy it over one page-sized piece at a time, translating the
//	address for each piece.
//
//	Returns the number of bytes actually copied into memory.
//----------------------------------------------------------------------

int
AddrSpace::ReadFile(int virtAddr, OpenFile *file, int size, int fileAddr)
{
    if (size <= 0)
	return 0;

    char *buffer = new char[size];
    int bytesRead = file->ReadAt(buffer, size, fileAddr);
    int copied = 0;

    while (copied < bytesRead) {
	int physAddr;
	int vaddr = virtAddr + copied;

	if (!Translate(vaddr, &physAddr)) {
	    printf("ReadFile: virtual address 0x%x is outside the address "
		   "space\n", vaddr);
	    break;
	}

	// copy up to the end of this page
	int roomInPage = PageSize - (vaddr % PageSize);
	int chunk = bytesRead - copied;
	if (chunk > roomInPage)
	    chunk = roomInPage;

	bcopy(buffer + copied, &(machine->mainMemory[physAddr]), chunk);
	copied += chunk;
    }

    delete [] buffer;
    return copied;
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
