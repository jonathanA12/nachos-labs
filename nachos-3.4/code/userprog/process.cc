
#include "copyright.h"
#include "process.h"

ProcessInfo *processList = NULL;
Semaphore *processLock = NULL;
int nextProcessId = 1;

ProcessInfo::ProcessInfo(int pid, int parentPid)
{
    processId = pid;
    parentProcessId = parentPid;
    exitStatus = 0;
    hasExited = false;
    hasJoined = false;
    exitSemaphore = new Semaphore("process exit", 0);
    next = NULL;
}

ProcessInfo::~ProcessInfo()
{
    delete exitSemaphore;
}

int RegisterChildProcess(int parentPid)
{
    processLock->P();

    int pid = nextProcessId++;
    ProcessInfo *info = new ProcessInfo(pid, parentPid);

    info->next = processList;
    processList = info;

    processLock->V();

    return pid;
}

bool RecordProcessExit(int pid, int status)
{
    processLock->P();

    ProcessInfo *info = processList;

    while (info != NULL && info->processId != pid) {
        info = info->next;
    }

    if (info == NULL) {
        processLock->V();
        return false;
    }

    info->exitStatus = status;
    info->hasExited = true;

    Semaphore *exitSemaphore = info->exitSemaphore;

    processLock->V();

    exitSemaphore->V();

    return true;
}

int JoinChildProcess(int parentPid, int childPid)
{
    processLock->P();

    ProcessInfo *info = processList;

    while (info != NULL && info->processId != childPid) {
        info = info->next;
    }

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
