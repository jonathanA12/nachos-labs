/* fork_multi_test.c  (Person 2 - Christian)
 *	Runs 3 forked processes at the same time.  Each child Yields a few
 *	times (so the processes take turns on the CPU) and then exits with
 *	its own status.  The parent Joins all three and exits with the sum.
 *
 *	Expected: children exit with 10, 20, 30 and
 *	          "Process 0 exits with 60"
 *	          (-1 means a Fork failed / not enough memory)
 */
#include "syscall.h"

void childA()
{
    int i;
    for (i = 0; i < 3; i++)
        Yield();
    Exit(10);
}

void childB()
{
    int i;
    for (i = 0; i < 3; i++)
        Yield();
    Exit(20);
}

void childC()
{
    int i;
    for (i = 0; i < 3; i++)
        Yield();
    Exit(30);
}

int main()
{
    int a, b, c, total;

    a = Fork(childA);
    b = Fork(childB);
    c = Fork(childC);
    if (a < 0 || b < 0 || c < 0)
        Exit(-1);

    Yield();                    /* let the children start */

    total = Join(a);
    total = total + Join(b);
    total = total + Join(c);
    Exit(total);                /* should be 60 */
}
