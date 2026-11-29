
#ifndef PROCESS_H
#define PROCESS_H

#include "synch.h"

class ProcessInfo {
public:
    int processId;
    int parentProcessId;
    int exitStatus;
    bool hasExited;
    bool hasJoined;

    Semaphore *exitSemaphore;
    ProcessInfo *next;

    ProcessInfo(int pid, int parentPid);
    ~ProcessInfo();
};

extern ProcessInfo *processList;
extern Semaphore *processLock;
extern int nextProcessId;

int RegisterChildProcess(int parentPid);
bool RecordProcessExit(int pid, int status);
int JoinChildProcess(int parentPid, int childPid);

#endif
