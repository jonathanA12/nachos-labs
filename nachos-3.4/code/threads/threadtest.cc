// threadtest.cc 
//	Simple test case for the threads assignment.
//
//	Create two threads, and have them context switch
//	back and forth between themselves by calling Thread::Yield, 
//	to illustratethe inner workings of the thread system.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"

#ifdef HW1_SEMAPHORES
#include "synch.h"
#endif
// testnum is set in main.cc
int testnum = 1;

//----------------------------------------------------------------------
// SimpleThread
// 	Loop 5 times, yielding the CPU to another ready thread 
//	each iteration.
//
//	"which" is simply a number identifying the thread, for debugging
//	purposes.
//----------------------------------------------------------------------
int SharedVariable;
#ifdef HW1_SEMAPHORES
Semaphore *sharedSemaphore;
Semaphore *barrierSemaphore;
int finishedThreads;
int totalThreads;
#endif

void
SimpleThread(int which)
{
    int num, val;

    for (num = 0; num < 5; num++) {

#ifdef HW1_SEMAPHORES
    sharedSemaphore->P();
#endif

    val = SharedVariable;
    printf("*** thread %d sees value %d\n", which, val);
    currentThread->Yield();
    SharedVariable = val + 1;

#ifdef HW1_SEMAPHORES
    sharedSemaphore->V();
#endif

    currentThread->Yield();
}
#ifdef HW1_SEMAPHORES
    sharedSemaphore->P();

    finishedThreads++;

    if (finishedThreads == totalThreads) {
        for (int i = 0; i < totalThreads; i++) {
            barrierSemaphore->V();
        }
    }

    sharedSemaphore->V();

    barrierSemaphore->P();
#endif
    val = SharedVariable;
    printf("Thread %d sees final value %d\n", which, val);
}
//---------------------------------------------------------------------
// ThreadTest1
// 	Set up a ping-pong between two threads, by forking a thread 
//	to call SimpleThread, and then calling SimpleThread ourselves.
//----------------------------------------------------------------------

void
ThreadTest(int n)
{
    int i;

    SharedVariable = 0;

#ifdef HW1_SEMAPHORES
    sharedSemaphore = new Semaphore("SharedVariable", 1);
    barrierSemaphore = new Semaphore("Barrier", 0);
    finishedThreads = 0;
    totalThreads = n + 1;
#endif

for (i = 1; i <= n; i++) {
        Thread *t = new Thread("forked thread");
        t->Fork(SimpleThread, i);
    }

    SimpleThread(0);
}

//----------------------------------------------------------------------
// ThreadTest
// 	Invoke a test routine.
//----------------------------------------------------------------------



