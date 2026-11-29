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