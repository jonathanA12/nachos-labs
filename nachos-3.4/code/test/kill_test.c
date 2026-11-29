#include "syscall.h"

void victim()
{
    while (1) {
        Yield();
    }
}

int main()
{
    SpaceId victimPid;

    victimPid = Fork(victim);

    if (victimPid < 0) {
        Exit(1);
    }

    Yield();

    if (Kill(victimPid) != 0) {
        Exit(2);
    }

    int status = Join(victimPid);

    if (status != -1) {
        Exit(3);
    }

    Exit(0);

    return 0;
}