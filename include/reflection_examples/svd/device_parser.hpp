#pragma once

#include "reflection_examples/svd/peripheral_parser.hpp"

namespace reflection_examples::svd::detail {
constexpr endian byte_order(std::string_view text)
{
    if (trim(text) == "big") {
        return endian::big;
    }
    if (trim(text) == "selectable") {
        return endian::selectable;
    }
    if (trim(text) == "other") {
        return endian::other;
    }
    return endian::little;
}

constexpr bool parse_cpu(std::string_view block, cpu_description &result, parse_error &error)
{
    if (block.empty()) {
        return true;
    }
    result.name = xml::value(block, "name");
    result.revision = xml::value(block, "revision");
    result.byte_order = byte_order(xml::value(block, "endian"));
    std::uint64_t priority_bits{};
    const auto priority_bits_text = xml::value(block, "nvicPrioBits");
    if (!priority_bits_text.empty() && (!xml::unsigned_integer(priority_bits_text, priority_bits) || priority_bits > std::numeric_limits<std::uint32_t>::max())) {
        error = parse_error::invalid_integer;
        return false;
    }
    const auto mpu_present = xml::value(block, "mpuPresent");
    const auto fpu_present = xml::value(block, "fpuPresent");
    const auto vendor_systick_config = xml::value(block, "vendorSystickConfig");
    if ((!mpu_present.empty() && !xml::boolean(mpu_present, result.mpu_present)) || (!fpu_present.empty() && !xml::boolean(fpu_present, result.fpu_present))
        || (!vendor_systick_config.empty() && !xml::boolean(vendor_systick_config, result.vendor_systick_config))) {
        error = parse_error::invalid_boolean;
        return false;
    }
    if (!priority_bits_text.empty()) {
        result.nvic_priority_bits = static_cast<std::uint32_t>(priority_bits);
    }
    return true;
}

constexpr bool parse_device(std::string_view block, device_description &result, parse_error &error)
{
    if (block.empty()) {
        return true;
    }
    result.name = xml::value(block, "name");
    result.vendor = xml::value(block, "vendor");
    result.vendor_id = xml::value(block, "vendorID");
    result.series = xml::value(block, "series");
    result.version = xml::value(block, "version");
    result.description = xml::value(block, "description");
    result.license_text = xml::value(block, "licenseText");
    std::uint64_t address_unit_bits{};
    std::uint64_t width{};
    const auto address_unit_bits_text = xml::value(block, "addressUnitBits");
    if (const auto width_text = xml::value(block, "width"); (!address_unit_bits_text.empty() && !xml::unsigned_integer(address_unit_bits_text, address_unit_bits))
                                                            || (!width_text.empty() && !xml::unsigned_integer(width_text, width))
                                                            || address_unit_bits > std::numeric_limits<std::uint32_t>::max() || width > std::numeric_limits<std::uint32_t>::max()) {
        error = parse_error::invalid_integer;
        return false;
    }
    result.address_unit_bits = static_cast<std::uint32_t>(address_unit_bits);
    result.width = static_cast<std::uint32_t>(width);
    const auto peripherals_begin = xml::opening(block, "peripherals");
    const auto defaults_block = peripherals_begin == std::string_view::npos ? block : block.substr(0, peripherals_begin);
    if (!register_property_group(defaults_block, result.defaults)) {
        error = parse_error::invalid_integer;
        return false;
    }
    return parse_cpu(xml::element(block, "cpu"), result.cpu, error);
}
}// namespace reflection_examples::svd::detail
