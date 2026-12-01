/* fork_test.c  (Person 2 - Christian)
 *	Basic Fork test: parent forks one child, the child exits with 5,
 *	the parent Joins it and exits with the child's status.
 *
 *	Expected: "Process 1 exits with 5" then "Process 0 exits with 5"
 */
#include "syscall.h"

void child()
{
    Exit(5);
}

int main()
{
    int pid, status;

    pid = Fork(child);
    if (pid < 0)
        Exit(-1);               /* fork failed */

    status = Join(pid);
    Exit(status);               /* should be 5 */
}
