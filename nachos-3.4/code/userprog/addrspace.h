// addrspace.h 
//	Data structures to keep track of executing user programs 
//	(address spaces).
//
//	Project 2 (Person 2 - Christian): each address space now gets its
//	own physical pages from the MemoryManager instead of assuming it
//	owns all of memory, so several processes can be loaded at once.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#ifndef ADDRSPACE_H
#define ADDRSPACE_H

#include "copyright.h"
#include "filesys.h"
#include "translate.h"

#define UserStackSize		1024 	// increase this as necessary!

class AddrSpace {
  public:
    AddrSpace(OpenFile *executable);	// Create an address space,
					// initializing it with the program
					// stored in the file "executable"
    AddrSpace(AddrSpace *parentSpace);	// Fork: create an exact copy of
					// another address space
    ~AddrSpace();			// De-allocate an address space
					// (gives its pages back)

    bool IsValid() const;		// FALSE if the file was bad or there
					// was not enough free memory --
					// caller must delete the space
					// and fail

    void InitRegisters();		// Initialize user-level CPU registers,
					// before jumping to user code

    void SaveState();			// Save/restore address space-specific
    void RestoreState();		// info on a context switch 

    // Virtual -> physical address for the kernel (same math the MMU
    // does).  Returns FALSE if virtAddr is outside this address space.
    bool Translate(int virtAddr, int *physAddr);

    // Copy "size" bytes at "fileAddr" in "file" into this address
    // space starting at virtual address "virtAddr", page by page.
    // Returns the number of bytes copied.
    int ReadFile(int virtAddr, OpenFile *file, int size, int fileAddr);

    unsigned int getNumPages() { return numPages; }

  private:
    TranslationEntry *pageTable;	// Assume linear page table translation
					// for now!
    unsigned int numPages;		// Number of pages in the virtual 
					// address space
    bool valid;				// did we get all the memory we need?

    bool AllocatePages();		// grab numPages physical pages
};

#endif // ADDRSPACE_H
