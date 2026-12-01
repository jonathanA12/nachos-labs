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
    int status;     /* declared at top: old MIPS gcc (C89) rejects
                       declarations after statements */

    victimPid = Fork(victim);

    if (victimPid < 0) {
        Exit(1);
    }

    Yield();

    if (Kill(victimPid) != 0) {
        Exit(2);
    }

    status = Join(victimPid);

    if (status != -1) {
        Exit(3);
    }

    Exit(0);

    return 0;
}