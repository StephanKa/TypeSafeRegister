#pragma once

#include "reflection_examples/svd/device_parser.hpp"

#include <cstddef>
#include <string_view>

namespace reflection_examples::svd {
template<std::size_t MaximumRegisters,
  std::size_t MaximumFields,
  std::size_t MaximumEnumeratedValues,
  std::size_t MaximumClusters,
  std::size_t MaximumInterrupts,
  std::size_t MaximumAddressBlocks>
struct parse_result
{
    device_description device{};
    peripheral_description<MaximumRegisters, MaximumFields, MaximumEnumeratedValues, MaximumClusters, MaximumInterrupts, MaximumAddressBlocks> peripheral{};
    parse_error error{ parse_error::none };

    constexpr explicit operator bool() const
    {
        return error == parse_error::none;
    }
};

template<std::size_t MaximumRegisters = 32,
  std::size_t MaximumFields = 32,
  std::size_t MaximumEnumeratedValues = 16,
  std::size_t MaximumClusters = 16,
  std::size_t MaximumInterrupts = 16,
  std::size_t MaximumAddressBlocks = 8>
constexpr parse_result<MaximumRegisters, MaximumFields, MaximumEnumeratedValues, MaximumClusters, MaximumInterrupts, MaximumAddressBlocks> parse(std::string_view xml_text)
{
    parse_result<MaximumRegisters, MaximumFields, MaximumEnumeratedValues, MaximumClusters, MaximumInterrupts, MaximumAddressBlocks> result;

    const auto device_block = xml::element(xml_text, "device");
    if (!device_block.empty() && !detail::parse_device(device_block, result.device, result.error)) {
        return result;
    }

    const auto peripheral_block = xml::element(xml_text, "peripheral");
    if (peripheral_block.empty()) {
        result.error = parse_error::missing_peripheral;
        return result;
    }
    if (!detail::parse_peripheral(peripheral_block, result.device.defaults, result.peripheral, result.error)) {
        return result;
    }
    return result;
}
}// namespace reflection_examples::svd
