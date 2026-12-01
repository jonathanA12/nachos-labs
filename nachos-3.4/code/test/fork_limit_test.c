/* fork_limit_test.c  (Person 2 - Christian)
 *	Tests the Memory Manager:
 *	  1. keep forking until Fork returns -1 (physical memory is full)
 *	  2. Join every child (their pages are given back on Exit)
 *	  3. Fork once more -- this must work again because the memory
 *	     was freed.
 *
 *	Exit status = (number of children that fit) * 10 + (1 if the
 *	              fork after cleanup worked, 0 if not)
 *	You should also see a "Not enough memory to fork" message.
 */
#include "syscall.h"

#define MAX_CHILDREN 20

void child()
{
    Exit(1);
}

int main()
{
    int pids[MAX_CHILDREN];
    int count = 0;
    int i, pid, again = 0;

    /* children don't run until we Join/Yield, so they all stay in memory */
    while (count < MAX_CHILDREN) {
        pid = Fork(child);
        if (pid < 0)
            break;
        pids[count] = pid;
        count++;
    }

    for (i = 0; i < count; i++)
        Join(pids[i]);

    pid = Fork(child);          /* memory should be free again */
    if (pid >= 0) {
        Join(pid);
        again = 1;
    }

    Exit(count * 10 + again);
}
