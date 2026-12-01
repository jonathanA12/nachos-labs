// memorymanager.h
//	Keeps track of which physical pages of main memory are free.
//
//	Every AddrSpace asks the MemoryManager for physical pages when it
//	is created (or forked) and gives them back when it is destroyed,
//	so several user processes can be in memory at the same time.
//
//	Person 2 (Christian) - Project 2

#ifndef MEMORYMANAGER_H
#define MEMORYMANAGER_H

#include "copyright.h"
#include "bitmap.h"

class MemoryManager {
  public:
    MemoryManager(int numPages);	// manage "numPages" physical pages
    ~MemoryManager();

    int getPage();			// allocate a free physical page;
					// returns its number, or -1 if
					// memory is full
    void clearPage(int pageNum);	// give a physical page back
    int getAvailable();			// how many pages are still free
    int getTotal() { return totalPages; }

  private:
    BitMap *pageMap;			// bit set = page in use
    int totalPages;
};

#endif // MEMORYMANAGER_H
