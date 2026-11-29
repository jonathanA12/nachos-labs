#include "syscall.h"

int main()
{
    int result;

    result = Exec("../test/exec_target");

    if (result == -1) {
        Exit(1);
    }

    Exit(2);

    return 0;
}