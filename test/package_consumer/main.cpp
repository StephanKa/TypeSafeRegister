#include <BitField.h>
#include <cstdint>

struct ConsumerTag
{
};

using ConsumerField = BitField<ConsumerTag, 3, 5, "CONSUMER", READWRITE, std::uint32_t>;

int main()
{
    static_assert(ConsumerField::mask == 0xF8U);
    static_assert(ConsumerField::accepts(31U));
    return ConsumerField::accepts(32U) ? 1 : 0;
}
