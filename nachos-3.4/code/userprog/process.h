#ifndef PROCESS_H
#define PROCESS_H

#include "synch.h"

class Thread;

// Process Control Block
class ProcessInfo {
public:
    int processId;
    int parentProcessId;
    int exitStatus;

    bool hasExited;
    bool hasJoined;
    bool killRequested;

    int killRequestedBy;

    Thread *thread;
    Semaphore *exitSemaphore;

    ProcessInfo *next;

    ProcessInfo(int pid, int parentPid);
    ~ProcessInfo();
};

// Global process management data
extern ProcessInfo *processList;
extern Semaphore *processLock;
extern int nextProcessId;

// Process Manager functions
int RegisterChildProcess(int parentPid);
bool RegisterInitialProcess(Thread *thread);
bool AttachProcessThread(int pid, Thread *thread);

bool RecordProcessExit(int pid, int status);

int JoinChildProcess(int parentPid, int childPid);

bool RequestProcessKill(int callerPid, int targetPid);

#endif