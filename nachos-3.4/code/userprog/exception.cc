#include "copyright.h"
#include "system.h"
#include "syscall.h"
#include "process.h"
#include "addrspace.h"

// Copy a filename from user memory into kernel memory.
static bool CopyStringFromUser(int address, char *buffer,
                               int maxLength)
{
    if (address < 0)
        return false;

    for (int i = 0; i < maxLength; i++) {
        int value;

        if (!machine->ReadMem(address + i, 1, &value))
            return false;

        buffer[i] = (char)value;

        if (buffer[i] == '\0')
            return i > 0;
    }

    buffer[maxLength - 1] = '\0';

    return false;
}

// Update the MIPS program counter after a system call.
static void AdvanceProgramCounter()
{
    machine->WriteRegister(PrevPCReg,
                           machine->ReadRegister(PCReg));

    machine->WriteRegister(PCReg,
                           machine->ReadRegister(NextPCReg));

    machine->WriteRegister(NextPCReg,
                           machine->ReadRegister(NextPCReg) + 4);
}

// Terminate the currently executing process.
static void TerminateCurrentProcess(int status)
{
    int pid = currentThread->processId;

    if (currentThread->killRequested) {
        printf("Process %d killed process %d\n",
               currentThread->killRequestedBy, pid);
    }

    printf("Process %d exits with %d\n", pid, status);

    currentThread->exitStatus = status;
    currentThread->hasExited = true;

    RecordProcessExit(pid, status);

    AddrSpace *space = currentThread->space;

    currentThread->space = NULL;

    delete space;

    currentThread->Finish();
}

// Implement Exec().
static void HandleExec(int filenameAddress)
{
    char filename[128];

    if (!CopyStringFromUser(filenameAddress,
                            filename,
                            sizeof(filename))) {

        machine->WriteRegister(2, -1);
        return;
    }

    printf("Exec Program: %d loading %s\n",
           currentThread->processId, filename);

    OpenFile *executable = fileSystem->Open(filename);

    if (executable == NULL) {
        machine->WriteRegister(2, -1);
        return;
    }

    AddrSpace *newSpace = new AddrSpace(executable);

    delete executable;

    if (!newSpace->IsValid()) {
        delete newSpace;
        machine->WriteRegister(2, -1);
        return;
    }

    // Replace the existing address space.
    AddrSpace *oldSpace = currentThread->space;

    currentThread->space = newSpace;

    delete oldSpace;

    // Initialize the new program.
    newSpace->InitRegisters();
    newSpace->RestoreState();

    // Start executing the new program.
    machine->Run();

    ASSERT(FALSE);
}

//----------------------------------------------------------------------
// Fork system call  (Person 2 - Christian)
//
//	SpaceId Fork(void (*func)());
//
//	Creates a child process whose memory is a copy of the parent's,
//	and starts the child running at user function "func".  The parent
//	gets the child's PID back (or -1 if there was not enough memory).
//
//	The child's function should end by calling Exit(); the child
//	starts with a copy of the parent's registers, so a plain "return"
//	from func would jump back into the parent's code.
//----------------------------------------------------------------------

// First thing the child's kernel thread runs.  Put the copied user
// registers into the machine, point the PC at "func", and start
// executing user code in the child's address space.
static void ForkChildStart(int funcAddr)
{
    currentThread->RestoreUserState();		// registers copied from parent
    currentThread->space->RestoreState();	// use the child's page table

    machine->WriteRegister(PCReg, funcAddr);
    machine->WriteRegister(NextPCReg, funcAddr + 4);
    machine->WriteRegister(PrevPCReg, funcAddr - 4);

    machine->Run();				// never returns
    ASSERT(FALSE);
}

static int HandleFork(int funcAddr)
{
    // 1. Duplicate the parent's address space (new physical pages from
    //    the MemoryManager, every page copied).
    AddrSpace *childSpace = new AddrSpace(currentThread->space);
    if (!childSpace->IsValid()) {
        delete childSpace;
        return -1;
    }

    // 2. Give the child a PID (PCB) so the parent can Join/Kill it.
    int childPid = RegisterChildProcess(currentThread->processId);
    if (childPid < 0) {
        delete childSpace;
        return -1;
    }

    // 3. Make the kernel thread that will run the child.
    Thread *child = new Thread("forked process");
    child->space = childSpace;
    child->processId = childPid;
    child->parentProcessId = currentThread->processId;
    AttachProcessThread(childPid, child);	// so Kill can find it

    // Copy the parent's CPU registers (the machine still holds them,
    // since the parent is in the middle of this system call) into the
    // child's saved register area.
    child->SaveUserState();

    printf("Process %d Fork: start at address 0x%x with %d pages memory\n",
           currentThread->processId, funcAddr, childSpace->getNumPages());

    // 4. Put the child on the ready queue.
    child->Fork(ForkChildStart, funcAddr);

    return childPid;
}

//----------------------------------------------------------------------
// ExceptionHandler
//----------------------------------------------------------------------

void ExceptionHandler(ExceptionType which)
{
    // Check whether this process has been asked to terminate.
    if (which == SyscallException &&
        currentThread->killRequested) {

        TerminateCurrentProcess(-1);
    }

    if (which != SyscallException) {
        printf("Unexpected user mode exception %d\n", which);
        ASSERT(FALSE);
        return;
    }

    int type = machine->ReadRegister(2);
    int pid = currentThread->processId;

    if (type == SC_Halt) {

        DEBUG('a', "Shutdown, initiated by user program.\n");

        interrupt->Halt();

    } else if (type == SC_Yield) {

        printf("System Call: %d invoked Yield\n", pid);

        currentThread->Yield();

    } else if (type == SC_Exit) {

        printf("System Call: %d invoked Exit\n", pid);

        int status = machine->ReadRegister(4);

        TerminateCurrentProcess(status);

    } else if (type == SC_Join) {

        printf("System Call: %d invoked Join\n", pid);

        int childPid = machine->ReadRegister(4);

        int status = JoinChildProcess(pid, childPid);

        machine->WriteRegister(2, status);

    } else if (type == SC_Fork) {

        printf("System Call: %d invoked Fork\n", pid);

        int funcAddr = machine->ReadRegister(4);

        machine->WriteRegister(2, HandleFork(funcAddr));

    } else if (type == SC_Exec) {

        printf("System Call: %d invoked Exec\n", pid);

        int filenameAddress = machine->ReadRegister(4);

        HandleExec(filenameAddress);

    } else if (type == SC_Kill) {

        printf("System Call: %d invoked Kill\n", pid);

        int targetPid = machine->ReadRegister(4);

        if (RequestProcessKill(pid, targetPid)) {

            machine->WriteRegister(2, 0);

            // Killing yourself means terminating immediately.
            if (targetPid == pid)
                TerminateCurrentProcess(-1);

        } else {

            printf("Process %d cannot kill process %d: doesn't exist\n",
                   pid, targetPid);

            machine->WriteRegister(2, -1);
        }

    } else {

        printf("Unexpected system call %d\n", type);

        ASSERT(FALSE);
    }

    AdvanceProgramCounter();
}