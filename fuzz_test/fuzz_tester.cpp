#include <BitField.h>
#include <EnumeratedField.h>

#include <cstddef>
#include <cstdint>

namespace {

enum class Mode : std::uint32_t
{
    Off = 0,
    On = 1,
};

struct FuzzTag
{
};

using ModeField = EnumeratedField<Mode, 4, 2, "MODE", READWRITE, std::uint32_t>;
using WidthField = BitField<FuzzTag, 8, 7, "WIDTH", READWRITE, std::uint32_t>;

}// namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t *data, const std::size_t size)
{
    if (size < 8) {
        return 0;
    }

    std::uint32_t raw{};
    for (std::size_t index = 0; index < 4; ++index) {
        raw |= static_cast<std::uint32_t>(data[index]) << (index * 8);
    }

    (void)WidthField::accepts(raw);

    const auto mode = static_cast<Mode>(raw & 0x3U);
    (void)ModeField::accepts(mode);
    (void)ModeField::encode(mode);
    (void)ModeField::decode(raw & 0xFU);

    return 0;
}
