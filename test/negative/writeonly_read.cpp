#include "common.hpp"

int main()
{
    WriteOnlyRegister reg;
    return static_cast<int>(reg());
}
