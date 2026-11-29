#include "syscall.h"

int main()
{
    int result;

    result = Exec("../test/does_not_exist");

    if (result == -1) {
        Exit(0);
    }

    Exit(1);

    return 0;
}