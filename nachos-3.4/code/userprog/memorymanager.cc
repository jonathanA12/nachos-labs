// memorymanager.cc
//	Physical page allocator for multiprogramming.
//
//	A BitMap with one bit per physical page records which pages are
//	in use.  Interrupts are turned off while the bitmap is touched so
//	that a context switch can never hand the same page to two
//	processes (Lock is not implemented in this version of Nachos).
//
//	Person 2 (Christian) - Project 2

#include "copyright.h"
#include "memorymanager.h"
#include "system.h"

MemoryManager::MemoryManager(int numPages)
{
    totalPages = numPages;
    pageMap = new BitMap(numPages);
}

MemoryManager::~MemoryManager()
{
    delete pageMap;
}

//----------------------------------------------------------------------
// MemoryManager::getPage
//	Find a free physical page, mark it used and return its number.
//	Returns -1 when there are no free pages left.
//----------------------------------------------------------------------

int
MemoryManager::getPage()
{
    IntStatus oldLevel = interrupt->SetLevel(IntOff);
    int page = pageMap->Find();		// Find() also marks it used
    (void) interrupt->SetLevel(oldLevel);

    DEBUG('m', "MemoryManager: allocated physical page %d\n", page);
    return page;
}

//----------------------------------------------------------------------
// MemoryManager::clearPage
//	Mark a physical page as free again.
//----------------------------------------------------------------------

void
MemoryManager::clearPage(int pageNum)
{
    ASSERT(pageNum >= 0 && pageNum < totalPages);

    IntStatus oldLevel = interrupt->SetLevel(IntOff);
    pageMap->Clear(pageNum);
    (void) interrupt->SetLevel(oldLevel);

    DEBUG('m', "MemoryManager: freed physical page %d\n", pageNum);
}

//----------------------------------------------------------------------
// MemoryManager::getAvailable
//	Number of physical pages that are currently free.
//----------------------------------------------------------------------

int
MemoryManager::getAvailable()
{
    IntStatus oldLevel = interrupt->SetLevel(IntOff);
    int n = pageMap->NumClear();
    (void) interrupt->SetLevel(oldLevel);
    return n;
}
