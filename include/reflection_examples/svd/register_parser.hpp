#pragma once

#include "reflection_examples/svd/field_parser.hpp"

#include <algorithm>
#include <ranges>

namespace reflection_examples::svd::detail {
template<std::size_t MaximumFields, std::size_t MaximumEnumeratedValues>
constexpr bool
  parse_register(std::string_view block, const register_properties &inherited, register_description<MaximumFields, MaximumEnumeratedValues> &result, parse_error &error)
{
    result.name = xml::value(block, "name");
    result.display_name = xml::value(block, "displayName");
    result.description = xml::value(block, "description");
    result.alternate_group = xml::value(block, "alternateGroup");
    result.alternate_register = xml::value(block, "alternateRegister");
    result.data_type = xml::value(block, "dataType");
    result.derived_from = xml::attribute(xml::opening_tag(block), "derivedFrom");
    if (result.name.empty()) {
        error = parse_error::missing_name;
        return false;
    }
    if (!is_cpp_identifier(result.name)) {
        error = parse_error::invalid_identifier;
        return false;
    }
    if (!xml::unsigned_integer(xml::value(block, "addressOffset"), result.address_offset)) {
        error = parse_error::invalid_integer;
        return false;
    }

    register_properties properties = inherited;
    if (!register_property_group(block, properties)) {
        error = parse_error::invalid_integer;
        return false;
    }
    if (!properties.size) {
        error = parse_error::missing_value;
        return false;
    }
    const auto width = properties.size.value();
    if (width != 8 && width != 16 && width != 32 && width != 64) {
        error = parse_error::unsupported_width;
        return false;
    }
    result.width_bits = width;
    result.access = properties.access ? properties.access.value() : access_mode::read_write;
    result.reset_value = properties.reset_value;
    result.reset_mask = properties.reset_mask;
    result.modified_write = modified_write(xml::value(block, "modifiedWriteValues"));
    result.read_side_effect = read_side_effect(xml::value(block, "readAction"));
    if (!dimension(block, result.dimension) || !write_constraint(block, result.write_constraint)) {
        error = parse_error::invalid_integer;
        return false;
    }

    std::size_t cursor{};
    std::uint64_t previous_end{};
    while (true) {
        const auto begin = xml::opening(block, "field", cursor);
        if (begin == std::string_view::npos) {
            break;
        }
        const auto field_block = xml::element(block, "field", begin);
        if (field_block.empty()) {
            error = parse_error::missing_value;
            return false;
        }
        if (result.field_count == MaximumFields) {
            error = parse_error::too_many_fields;
            return false;
        }
        auto &field = result.fields[result.field_count];
        if (!parse_field(field_block, result.width_bits, result.access, field, error)) {
            return false;
        }
        const auto duplicate = std::ranges::any_of(result.fields_range(), [&field](const auto &existing) { return existing.name == field.name; });
        if (duplicate) {
            error = parse_error::duplicate_field;
            return false;
        }
        if (field.bit_offset < previous_end) {
            error = parse_error::overlapping_field;
            return false;
        }
        previous_end = field.bit_offset + field.bit_width;
        ++result.field_count;
        cursor = begin + field_block.size();
    }
    return true;
}

template<std::size_t MaximumRegisters, std::size_t MaximumFields, std::size_t MaximumEnumeratedValues>
constexpr bool parse_registers(std::string_view block,
  const register_properties &inherited,
  std::array<register_description<MaximumFields, MaximumEnumeratedValues>, MaximumRegisters> &registers,
  std::size_t &count,
  parse_error &error,
  std::size_t accepted_cluster_depth)
{
    std::size_t cursor{};
    std::uint64_t previous_end{};
    while (true) {
        const auto begin = xml::opening(block, "register", cursor);
        if (begin == std::string_view::npos) {
            return true;
        }
        const auto register_block = xml::element(block, "register", begin);
        if (register_block.empty()) {
            error = parse_error::missing_value;
            return false;
        }
        cursor = begin + register_block.size();
        if (xml::nesting_depth(block, "cluster", begin) != accepted_cluster_depth) {
            continue;
        }
        if (count == MaximumRegisters) {
            error = parse_error::too_many_registers;
            return false;
        }
        auto &description = registers[count];
        if (!parse_register(register_block, inherited, description, error)) {
            return false;
        }
        const auto duplicate = std::ranges::any_of(std::span{ registers }.first(count), [&description](const auto &existing) { return existing.name == description.name; });
        if (duplicate) {
            error = parse_error::duplicate_register;
            return false;
        }
        if (description.address_offset < previous_end && description.alternate_register.empty() && description.alternate_group.empty()) {
            error = parse_error::overlapping_register;
            return false;
        }
        previous_end = description.address_offset + description.width_bits / 8;
        ++count;
    }
}
}// namespace reflection_examples::svd::detail
