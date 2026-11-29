#include "copyright.h"
#include "process.h"
#include "system.h"

ProcessInfo *processList = NULL;
Semaphore *processLock = NULL;
int nextProcessId = 1;

static ProcessInfo *FindProcessInfo(int pid)
{
    ProcessInfo *info = processList;

    while (info != NULL) {
        if (info->processId == pid)
            return info;

        info = info->next;
    }

    return NULL;
}

ProcessInfo::ProcessInfo(int pid, int parentPid)
{
    processId = pid;
    parentProcessId = parentPid;

    exitStatus = 0;

    hasExited = false;
    hasJoined = false;
    killRequested = false;

    killRequestedBy = -1;

    thread = NULL;

    exitSemaphore = new Semaphore("process exit", 0);

    next = NULL;
}

ProcessInfo::~ProcessInfo()
{
    delete exitSemaphore;
}

// Register the initial process (PID 0)
bool RegisterInitialProcess(Thread *newThread)
{
    if (processLock == NULL || newThread == NULL)
        return false;

    processLock->P();

    ProcessInfo *info = FindProcessInfo(0);

    if (info == NULL) {
        info = new ProcessInfo(0, -1);

        info->next = processList;
        processList = info;
    }

    info->thread = newThread;

    processLock->V();

    return true;
}

// Register a child process and assign a PID
int RegisterChildProcess(int parentPid)
{
    if (processLock == NULL)
        return -1;

    processLock->P();

    int pid = nextProcessId++;

    ProcessInfo *info = new ProcessInfo(pid, parentPid);

    info->next = processList;
    processList = info;

    processLock->V();

    return pid;
}

// Associate a registered process with its Nachos thread
bool AttachProcessThread(int pid, Thread *newThread)
{
    if (processLock == NULL || newThread == NULL)
        return false;

    processLock->P();

    ProcessInfo *info = FindProcessInfo(pid);

    if (info == NULL || info->hasExited) {
        processLock->V();
        return false;
    }

    info->thread = newThread;

    processLock->V();

    return true;
}

// Record process termination and wake any waiting parent
bool RecordProcessExit(int pid, int status)
{
    if (processLock == NULL)
        return false;

    processLock->P();

    ProcessInfo *info = FindProcessInfo(pid);

    if (info == NULL || info->hasExited) {
        processLock->V();
        return false;
    }

    info->exitStatus = status;
    info->hasExited = true;
    info->thread = NULL;

    Semaphore *exitSemaphore = info->exitSemaphore;

    processLock->V();

    exitSemaphore->V();

    return true;
}

// Wait for a child process and retrieve its exit status
int JoinChildProcess(int parentPid, int childPid)
{
    if (processLock == NULL)
        return -1;

    processLock->P();

    ProcessInfo *info = FindProcessInfo(childPid);

    if (info == NULL ||
        info->parentProcessId != parentPid ||
        info->hasJoined) {

        processLock->V();
        return -1;
    }

    info->hasJoined = true;

    Semaphore *exitSemaphore = info->exitSemaphore;

    processLock->V();

    exitSemaphore->P();

    processLock->P();

    int status = info->exitStatus;

    ProcessInfo **current = &processList;

    while (*current != NULL && *current != info) {
        current = &((*current)->next);
    }

    if (*current == info) {
        *current = info->next;
    }

    processLock->V();

    delete info;

    return status;
}

// Request termination of another process
bool RequestProcessKill(int callerPid, int targetPid)
{
    if (processLock == NULL)
        return false;

    processLock->P();

    ProcessInfo *info = FindProcessInfo(targetPid);

    if (info == NULL ||
        info->hasExited ||
        info->thread == NULL ||
        info->killRequested) {

        processLock->V();
        return false;
    }

    info->killRequested = true;
    info->killRequestedBy = callerPid;

    info->thread->killRequested = true;
    info->thread->killRequestedBy = callerPid;

    processLock->V();

    return true;
}