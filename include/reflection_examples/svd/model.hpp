#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace reflection_examples::svd {
enum class access_mode
{
    read_only,
    write_only,
    read_write
};

enum class enum_usage
{
    read,
    write,
    read_write
};

enum class modified_write_values
{
    none,
    one_to_clear,
    one_to_set,
    one_to_toggle,
    zero_to_clear,
    zero_to_set,
    zero_to_toggle,
    clear,
    set,
    modify
};

enum class read_action
{
    none,
    clear,
    set,
    modify,
    modify_external
};

enum class endian
{
    little,
    big,
    selectable,
    other
};

enum class address_block_usage
{
    registers,
    buffer,
    reserved
};

enum class write_constraint_kind
{
    none,
    write_as_read,
    use_enumerated_values,
    range
};

enum class parse_error
{
    none,
    missing_device,
    missing_peripheral,
    missing_name,
    missing_value,
    invalid_integer,
    invalid_boolean,
    invalid_identifier,
    invalid_bit_range,
    duplicate_register,
    duplicate_field,
    duplicate_enumerated_value,
    unsupported_width,
    overlapping_register,
    overlapping_field,
    field_out_of_range,
    enumerated_value_out_of_range,
    too_many_registers,
    too_many_fields,
    too_many_enumerated_values,
    too_many_clusters,
    too_many_interrupts,
    too_many_address_blocks
};

struct register_properties
{
    std::optional<std::uint32_t> size{};
    std::optional<access_mode> access{};
    std::optional<std::uint64_t> reset_value{};
    std::optional<std::uint64_t> reset_mask{};
};

struct dimension_index_description
{
    std::string_view name;
    std::uint64_t value{};
};

struct dimension_description
{
    std::optional<std::uint32_t> count{};
    std::optional<std::uint64_t> increment{};
    std::string_view index;
    std::string_view name;
    std::string_view array_index_name;
    std::array<dimension_index_description, 16> array_indices{};
    std::size_t array_index_count{};

    constexpr auto array_indices_range() const
    {
        return std::span{ array_indices }.first(array_index_count);
    }
};

struct write_constraint_description
{
    write_constraint_kind kind{ write_constraint_kind::none };
    std::optional<std::uint64_t> minimum{};
    std::optional<std::uint64_t> maximum{};
};

struct enumerated_value_description
{
    std::string_view name;
    std::string_view description;
    std::string_view derived_from;
    std::uint64_t value{};
    bool is_default{};
    enum_usage usage{ enum_usage::read_write };
};

template<std::size_t MaximumEnumeratedValues>
struct field_description
{
    std::string_view name;
    std::string_view description;
    std::string_view derived_from;
    std::uint32_t bit_offset{};
    std::uint32_t bit_width{};
    access_mode access{ access_mode::read_write };
    std::optional<std::uint64_t> reset_value{};
    modified_write_values modified_write{ modified_write_values::none };
    read_action read_side_effect{ read_action::none };
    write_constraint_description write_constraint{};
    std::array<enumerated_value_description, MaximumEnumeratedValues> enumerated_values{};
    std::size_t enumerated_value_count{};

    constexpr auto enumerated_values_range() const
    {
        return std::span{ enumerated_values }.first(enumerated_value_count);
    }
};

template<std::size_t MaximumFields, std::size_t MaximumEnumeratedValues>
struct register_description
{
    std::string_view name;
    std::string_view display_name;
    std::string_view description;
    std::string_view alternate_group;
    std::string_view alternate_register;
    std::string_view data_type;
    std::string_view derived_from;
    std::uint64_t address_offset{};
    std::uint32_t width_bits{};
    access_mode access{ access_mode::read_write };
    std::optional<std::uint64_t> reset_value{};
    std::optional<std::uint64_t> reset_mask{};
    modified_write_values modified_write{ modified_write_values::none };
    read_action read_side_effect{ read_action::none };
    write_constraint_description write_constraint{};
    dimension_description dimension{};
    std::array<field_description<MaximumEnumeratedValues>, MaximumFields> fields{};
    std::size_t field_count{};

    constexpr auto fields_range() const
    {
        return std::span{ fields }.first(field_count);
    }
};

struct address_block_description
{
    std::uint64_t offset{};
    std::uint64_t size{};
    address_block_usage usage{ address_block_usage::registers };
};

struct interrupt_description
{
    std::string_view name;
    std::string_view description;
    std::uint32_t value{};
};

template<std::size_t MaximumRegisters, std::size_t MaximumFields, std::size_t MaximumEnumeratedValues>
struct cluster_description
{
    std::string_view name;
    std::string_view description;
    std::string_view derived_from;
    std::string_view parent_name;
    std::uint64_t address_offset{};
    dimension_description dimension{};
    std::array<register_description<MaximumFields, MaximumEnumeratedValues>, MaximumRegisters> registers{};
    std::size_t register_count{};

    constexpr auto registers_range() const
    {
        return std::span{ registers }.first(register_count);
    }
};

template<std::size_t MaximumRegisters,
  std::size_t MaximumFields,
  std::size_t MaximumEnumeratedValues,
  std::size_t MaximumClusters,
  std::size_t MaximumInterrupts,
  std::size_t MaximumAddressBlocks>
struct peripheral_description
{
    std::string_view name;
    std::string_view description;
    std::string_view group_name;
    std::string_view prepend_to_name;
    std::string_view append_to_name;
    std::string_view header_struct_name;
    std::string_view version;
    std::string_view derived_from;
    std::uint64_t base_address{};
    register_properties defaults{};
    std::array<register_description<MaximumFields, MaximumEnumeratedValues>, MaximumRegisters> registers{};
    std::size_t register_count{};
    std::array<cluster_description<MaximumRegisters, MaximumFields, MaximumEnumeratedValues>, MaximumClusters> clusters{};
    std::size_t cluster_count{};
    std::array<interrupt_description, MaximumInterrupts> interrupts{};
    std::size_t interrupt_count{};
    std::array<address_block_description, MaximumAddressBlocks> address_blocks{};
    std::size_t address_block_count{};

    constexpr auto clusters_range() const
    {
        return std::span{ clusters }.first(cluster_count);
    }

    constexpr auto registers_range() const
    {
        return std::span{ registers }.first(register_count);
    }

    constexpr auto interrupts_range() const
    {
        return std::span{ interrupts }.first(interrupt_count);
    }

    constexpr auto address_blocks_range() const
    {
        return std::span{ address_blocks }.first(address_block_count);
    }
};

struct cpu_description
{
    std::string_view name;
    std::string_view revision;
    endian byte_order{ endian::little };
    bool mpu_present{};
    bool fpu_present{};
    std::uint32_t nvic_priority_bits{};
    bool vendor_systick_config{};
};

struct device_description
{
    std::string_view name;
    std::string_view vendor;
    std::string_view vendor_id;
    std::string_view series;
    std::string_view version;
    std::string_view description;
    std::string_view license_text;
    cpu_description cpu{};
    std::uint32_t address_unit_bits{};
    std::uint32_t width{};
    register_properties defaults{};
};
}// namespace reflection_examples::svd
