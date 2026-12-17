#pragma once

#include "reflection_examples/svd/model.hpp"
#include "reflection_examples/svd/properties_parser.hpp"

#include <algorithm>
#include <ranges>

namespace reflection_examples::svd::detail {
constexpr bool bit_range(std::string_view block, std::uint64_t &offset, std::uint64_t &width)
{
    const auto bit_offset = xml::value(block, "bitOffset");
    if (const auto bit_width = xml::value(block, "bitWidth"); !bit_offset.empty() || !bit_width.empty()) {
        return xml::unsigned_integer(bit_offset, offset) && xml::unsigned_integer(bit_width, width);
    }

    std::uint64_t least{};
    std::uint64_t most{};
    const auto lsb = xml::value(block, "lsb");
    if (const auto msb = xml::value(block, "msb"); !lsb.empty() || !msb.empty()) {
        if (!xml::unsigned_integer(lsb, least) || !xml::unsigned_integer(msb, most) || most < least) {
            return false;
        }
        offset = least;
        width = most - least + 1;
        return true;
    }

    auto range = trim(xml::value(block, "bitRange"));
    if (range.size() < 5 || range.front() != '[' || range.back() != ']') {
        return false;
    }
    range.remove_prefix(1);
    range.remove_suffix(1);
    const auto colon = range.find(':');
    if (colon == std::string_view::npos || !xml::unsigned_integer(range.substr(0, colon), most) || !xml::unsigned_integer(range.substr(colon + 1), least) || most < least) {
        return false;
    }
    offset = least;
    width = most - least + 1;
    return true;
}

template<std::size_t MaximumEnumeratedValues>
constexpr bool parse_enumerated_values(std::string_view field_block, field_description<MaximumEnumeratedValues> &field, parse_error &error)
{
    std::size_t group_cursor{};
    while (true) {
        const auto group_begin = xml::opening(field_block, "enumeratedValues", group_cursor);
        if (group_begin == std::string_view::npos) {
            return true;
        }
        const auto group = xml::element(field_block, "enumeratedValues", group_begin);
        if (group.empty()) {
            error = parse_error::missing_value;
            return false;
        }
        const auto group_tag = xml::opening_tag(group);
        auto usage_text = xml::attribute(group_tag, "usage");
        if (usage_text.empty()) {
            usage_text = xml::value(group, "usage");
        }
        const auto group_usage = usage(usage_text);
        const auto group_derived_from = xml::attribute(group_tag, "derivedFrom");

        std::size_t cursor{};
        while (true) {
            const auto begin = xml::opening(group, "enumeratedValue", cursor);
            if (begin == std::string_view::npos) {
                break;
            }
            const auto value_block = xml::element(group, "enumeratedValue", begin);
            if (value_block.empty()) {
                error = parse_error::missing_value;
                return false;
            }
            if (field.enumerated_value_count == MaximumEnumeratedValues) {
                error = parse_error::too_many_enumerated_values;
                return false;
            }

            enumerated_value_description value;
            value.name = xml::value(value_block, "name");
            value.description = xml::value(value_block, "description");
            value.derived_from = xml::attribute(xml::opening_tag(value_block), "derivedFrom");
            if (value.derived_from.empty()) {
                value.derived_from = group_derived_from;
            }
            value.usage = group_usage;
            if (value.name.empty()) {
                error = parse_error::missing_name;
                return false;
            }
            if (!is_cpp_identifier(value.name)) {
                error = parse_error::invalid_identifier;
                return false;
            }
            if (const auto default_text = xml::value(value_block, "isDefault"); !default_text.empty() && !xml::boolean(default_text, value.is_default)) {
                error = parse_error::invalid_boolean;
                return false;
            }
            if (!xml::unsigned_integer(xml::value(value_block, "value"), value.value)) {
                error = parse_error::invalid_integer;
                return false;
            }
            if (field.bit_width < 64 && value.value >= (std::uint64_t{ 1 } << field.bit_width)) {
                error = parse_error::enumerated_value_out_of_range;
                return false;
            }
            const auto duplicate =
              std::ranges::any_of(field.enumerated_values_range(), [&value](const auto &existing) { return existing.name == value.name || existing.value == value.value; });
            if (duplicate) {
                error = parse_error::duplicate_enumerated_value;
                return false;
            }
            field.enumerated_values[field.enumerated_value_count++] = value;
            cursor = begin + value_block.size();
        }
        group_cursor = group_begin + group.size();
    }
}

template<std::size_t MaximumEnumeratedValues>
constexpr bool
  parse_field(std::string_view block, std::uint32_t register_width, access_mode inherited_access, field_description<MaximumEnumeratedValues> &field, parse_error &error)
{
    field.name = xml::value(block, "name");
    field.description = xml::value(block, "description");
    field.derived_from = xml::attribute(xml::opening_tag(block), "derivedFrom");
    if (field.name.empty()) {
        error = parse_error::missing_name;
        return false;
    }
    if (!is_cpp_identifier(field.name)) {
        error = parse_error::invalid_identifier;
        return false;
    }

    std::uint64_t offset{};
    std::uint64_t width{};
    if (!bit_range(block, offset, width)) {
        error = parse_error::invalid_bit_range;
        return false;
    }
    if (width == 0 || offset > std::numeric_limits<std::uint32_t>::max() || width > std::numeric_limits<std::uint32_t>::max() || offset + width > register_width) {
        error = parse_error::field_out_of_range;
        return false;
    }
    field.bit_offset = static_cast<std::uint32_t>(offset);
    field.bit_width = static_cast<std::uint32_t>(width);
    const auto access_text = xml::value(block, "access");
    field.access = access_text.empty() ? inherited_access : access(access_text);
    if (!optional_unsigned(block, "resetValue", field.reset_value)) {
        error = parse_error::invalid_integer;
        return false;
    }
    field.modified_write = modified_write(xml::value(block, "modifiedWriteValues"));
    field.read_side_effect = read_side_effect(xml::value(block, "readAction"));
    if (!write_constraint(block, field.write_constraint)) {
        error = parse_error::invalid_integer;
        return false;
    }
    return parse_enumerated_values(block, field, error);
}
}// namespace reflection_examples::svd::detail
