#include "common.hpp"

int main()
{
    FirstRegister reg;
    reg.modify(FirstField{}, 1U, SecondField{}, 1U);
}
