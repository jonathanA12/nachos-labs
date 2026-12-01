/* fork_memory_test.c  (Person 2 - Christian)
 *	Checks that Fork really COPIES the parent's memory:
 *	  - the child sees the values the parent had when it forked
 *	  - when the child changes memory, the parent's copy is untouched
 *	Uses a global in the data segment and an array in bss that spans
 *	several pages.
 *
 *	Expected: child exits with 1 (it saw the right values) and
 *	          "Process 0 exits with 1" (parent's memory unchanged).
 *	          0 means a check failed, -1 means Fork failed.
 */
#include "syscall.h"

int value = 100;                /* initialized data */
int buffer[100];                /* uninitialized data (bss), > 3 pages */

void child()
{
    int ok = 1;

    if (value != 111) ok = 0;           /* copy of parent's value */
    if (buffer[0] != 3) ok = 0;
    if (buffer[99] != 4) ok = 0;

    value = 999;                        /* change OUR copy only */
    buffer[0] = 7;
    buffer[99] = 8;

    Exit(ok);
}

int main()
{
    int pid, childOk;

    value = 111;
    buffer[0] = 3;
    buffer[99] = 4;

    pid = Fork(child);
    if (pid < 0)
        Exit(-1);

    childOk = Join(pid);

    if (childOk == 1 && value == 111 && buffer[0] == 3 && buffer[99] == 4)
        Exit(1);                        /* pass */
    Exit(0);                            /* fail */
}
