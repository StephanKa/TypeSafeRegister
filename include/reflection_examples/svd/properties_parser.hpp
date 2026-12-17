#pragma once

#include "reflection_examples/svd/model.hpp"
#include "reflection_examples/svd/xml.hpp"

namespace reflection_examples::svd::detail {
constexpr access_mode access(std::string_view text)
{
    if (trim(text) == "read-only") {
        return access_mode::read_only;
    }
    if (trim(text) == "write-only") {
        return access_mode::write_only;
    }
    return access_mode::read_write;
}

constexpr enum_usage usage(std::string_view text)
{
    if (trim(text) == "read") {
        return enum_usage::read;
    }
    if (trim(text) == "write") {
        return enum_usage::write;
    }
    return enum_usage::read_write;
}

constexpr modified_write_values modified_write(std::string_view text)
{
    text = trim(text);
    if (text == "oneToClear") {
        return modified_write_values::one_to_clear;
    }
    if (text == "oneToSet") {
        return modified_write_values::one_to_set;
    }
    if (text == "oneToToggle") {
        return modified_write_values::one_to_toggle;
    }
    if (text == "zeroToClear") {
        return modified_write_values::zero_to_clear;
    }
    if (text == "zeroToSet") {
        return modified_write_values::zero_to_set;
    }
    if (text == "zeroToToggle") {
        return modified_write_values::zero_to_toggle;
    }
    if (text == "clear") {
        return modified_write_values::clear;
    }
    if (text == "set") {
        return modified_write_values::set;
    }
    if (text == "modify") {
        return modified_write_values::modify;
    }
    return modified_write_values::none;
}

constexpr read_action read_side_effect(std::string_view text)
{
    text = trim(text);
    if (text == "clear") {
        return read_action::clear;
    }
    if (text == "set") {
        return read_action::set;
    }
    if (text == "modify") {
        return read_action::modify;
    }
    if (text == "modifyExternal") {
        return read_action::modify_external;
    }
    return read_action::none;
}

template<typename Value>
constexpr bool optional_unsigned(std::string_view block, std::string_view tag, std::optional<Value> &output)
{
    const auto text = xml::value(block, tag);
    if (text.empty()) {
        return true;
    }
    std::uint64_t parsed{};
    if (!xml::unsigned_integer(text, parsed)) {
        return false;
    }
    output = static_cast<Value>(parsed);
    return true;
}

constexpr bool register_property_group(std::string_view block, register_properties &properties)
{
    if (!optional_unsigned(block, "size", properties.size) || !optional_unsigned(block, "resetValue", properties.reset_value)
        || !optional_unsigned(block, "resetMask", properties.reset_mask)) {
        return false;
    }
    if (const auto access_text = xml::value(block, "access"); !access_text.empty()) {
        properties.access = access(access_text);
    }
    return true;
}

constexpr bool dimension(std::string_view block, dimension_description &result)
{
    if (!optional_unsigned(block, "dim", result.count) || !optional_unsigned(block, "dimIncrement", result.increment)) {
        return false;
    }
    result.index = xml::value(block, "dimIndex");
    result.name = xml::value(block, "dimName");
    const auto array_index = xml::element(block, "dimArrayIndex");
    result.array_index_name = xml::value(array_index, "headerEnumName");
    std::size_t cursor{};
    while (!array_index.empty()) {
        const auto begin = xml::opening(array_index, "enumeratedValue", cursor);
        if (begin == std::string_view::npos) {
            break;
        }
        const auto item = xml::element(array_index, "enumeratedValue", begin);
        if (item.empty() || result.array_index_count == result.array_indices.size()) {
            return false;
        }
        auto &output = result.array_indices[result.array_index_count++];
        output.name = xml::value(item, "name");
        if (output.name.empty() || !xml::unsigned_integer(xml::value(item, "value"), output.value)) {
            return false;
        }
        cursor = begin + item.size();
    }
    return true;
}

constexpr bool write_constraint(std::string_view block, write_constraint_description &result)
{
    const auto constraint = xml::element(block, "writeConstraint");
    if (constraint.empty()) {
        return true;
    }
    bool flag{};
    const auto write_as_read = xml::value(constraint, "writeAsRead");
    if (!write_as_read.empty()) {
        if (!xml::boolean(write_as_read, flag))
            return false;
        if (flag)
            result.kind = write_constraint_kind::write_as_read;
    }
    const auto use_enums = xml::value(constraint, "useEnumeratedValues");
    if (!use_enums.empty()) {
        if (!xml::boolean(use_enums, flag))
            return false;
        if (flag)
            result.kind = write_constraint_kind::use_enumerated_values;
    }
    const auto range = xml::element(constraint, "range");
    if (!range.empty()) {
        result.kind = write_constraint_kind::range;
        if (!optional_unsigned(range, "minimum", result.minimum) || !optional_unsigned(range, "maximum", result.maximum)) {
            return false;
        }
    }
    return true;
}
}// namespace reflection_examples::svd::detail
