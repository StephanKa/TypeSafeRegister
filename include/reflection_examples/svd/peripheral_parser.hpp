#pragma once

#include "reflection_examples/svd/cluster_parser.hpp"

namespace reflection_examples::svd::detail {
constexpr address_block_usage address_usage(std::string_view text)
{
    if (trim(text) == "buffer") {
        return address_block_usage::buffer;
    }
    if (trim(text) == "reserved") {
        return address_block_usage::reserved;
    }
    return address_block_usage::registers;
}

template<typename Peripheral>
constexpr bool parse_address_blocks(std::string_view block, Peripheral &result, parse_error &error)
{
    std::size_t cursor{};
    while (true) {
        const auto begin = xml::opening(block, "addressBlock", cursor);
        if (begin == std::string_view::npos) {
            return true;
        }
        const auto item = xml::element(block, "addressBlock", begin);
        if (item.empty()) {
            error = parse_error::missing_value;
            return false;
        }
        if (result.address_block_count == result.address_blocks.size()) {
            error = parse_error::too_many_address_blocks;
            return false;
        }
        auto &output = result.address_blocks[result.address_block_count++];
        if (!xml::unsigned_integer(xml::value(item, "offset"), output.offset) || !xml::unsigned_integer(xml::value(item, "size"), output.size)) {
            error = parse_error::invalid_integer;
            return false;
        }
        output.usage = address_usage(xml::value(item, "usage"));
        cursor = begin + item.size();
    }
}

template<typename Peripheral>
constexpr bool parse_interrupts(std::string_view block, Peripheral &result, parse_error &error)
{
    std::size_t cursor{};
    while (true) {
        const auto begin = xml::opening(block, "interrupt", cursor);
        if (begin == std::string_view::npos) {
            return true;
        }
        const auto item = xml::element(block, "interrupt", begin);
        if (item.empty()) {
            error = parse_error::missing_value;
            return false;
        }
        if (result.interrupt_count == result.interrupts.size()) {
            error = parse_error::too_many_interrupts;
            return false;
        }
        auto &output = result.interrupts[result.interrupt_count++];
        output.name = xml::value(item, "name");
        output.description = xml::value(item, "description");
        std::uint64_t value{};
        if (output.name.empty()) {
            error = parse_error::missing_name;
            return false;
        }
        if (!is_cpp_identifier(output.name)) {
            error = parse_error::invalid_identifier;
            return false;
        }
        if (!xml::unsigned_integer(xml::value(item, "value"), value) || value > std::numeric_limits<std::uint32_t>::max()) {
            error = parse_error::invalid_integer;
            return false;
        }
        output.value = static_cast<std::uint32_t>(value);
        cursor = begin + item.size();
    }
}

template<typename Peripheral>
constexpr bool parse_peripheral(std::string_view block, const register_properties &device_defaults, Peripheral &result, parse_error &error)
{
    result.name = xml::value(block, "name");
    result.description = xml::value(block, "description");
    result.group_name = xml::value(block, "groupName");
    result.prepend_to_name = xml::value(block, "prependToName");
    result.append_to_name = xml::value(block, "appendToName");
    result.header_struct_name = xml::value(block, "headerStructName");
    result.version = xml::value(block, "version");
    result.derived_from = xml::attribute(xml::opening_tag(block), "derivedFrom");
    if (result.name.empty()) {
        error = parse_error::missing_name;
        return false;
    }
    if (!is_cpp_identifier(result.name)) {
        error = parse_error::invalid_identifier;
        return false;
    }
    if (!xml::unsigned_integer(xml::value(block, "baseAddress"), result.base_address)) {
        error = parse_error::invalid_integer;
        return false;
    }

    result.defaults = device_defaults;
    const auto registers_begin = xml::opening(block, "registers");
    const auto property_header = registers_begin == std::string_view::npos ? block : block.substr(0, registers_begin);
    if (!register_property_group(property_header, result.defaults)) {
        error = parse_error::invalid_integer;
        return false;
    }
    return parse_address_blocks(block, result, error) && parse_interrupts(block, result, error)
           && parse_registers(block, result.defaults, result.registers, result.register_count, error, 0)
           && parse_clusters(block, result.defaults, result.clusters, result.cluster_count, error);
}
}// namespace reflection_examples::svd::detail
