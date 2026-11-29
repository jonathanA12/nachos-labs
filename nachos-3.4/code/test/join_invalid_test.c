#include "syscall.h"

int main()
{
    int result = Join(99);

    if (result == -1) {
        Exit(0);
    }

    Exit(1);
    return 0;
}
