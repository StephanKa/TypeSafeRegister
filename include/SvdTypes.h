#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace details {

/**
 * @brief Compile-time list of types with size and membership queries.
 * @tparam Types Types represented by the list.
 */
template<typename... Types>
struct TypeList
{
    /** @brief Number of types in the list. */
    static constexpr std::size_t size = sizeof...(Types);

    /**
     * @brief Whether a type is present in the list.
     * @tparam Type Type to test for membership.
     */
    template<typename Type>
    static constexpr bool contains = (std::is_same_v<Type, Types> || ...);
};

/** @brief Access permission declared by an SVD register or field. */
enum class Access : std::uint8_t
{
    /** @brief Register or field permits reads only. */
    ReadOnly,
    /** @brief Register or field permits writes only. */
    WriteOnly,
    /** @brief Register or field permits reads and writes. */
    ReadWrite,
    /** @brief Register or field permits one write. */
    WriteOnce,
    /** @brief Register or field permits reads and one write. */
    ReadWriteOnce,
};

/** @brief Write side effect declared by an SVD modifiedWriteValues element. */
enum class ModifiedWriteValue : std::uint8_t
{
    /** @brief Writing the field value has no special effect. */
    None,
    /** @brief Writing any value clears the field. */
    Clear,
    /** @brief Writing any value sets the field. */
    Set,
    /** @brief Writing replaces the field value. */
    Modify,
    /** @brief Writing one to a bit clears it. */
    OneToClear,
    /** @brief Writing one to a bit sets it. */
    OneToSet,
    /** @brief Writing one to a bit toggles it. */
    OneToToggle,
    /** @brief Writing zero to a bit clears it. */
    ZeroToClear,
    /** @brief Writing zero to a bit sets it. */
    ZeroToSet,
    /** @brief Writing zero to a bit toggles it. */
    ZeroToToggle,
};

/** @brief Read side effect declared by an SVD readAction element. */
enum class ReadAction : std::uint8_t
{
    /** @brief Reading has no special effect. */
    None,
    /** @brief Reading clears the field or register. */
    Clear,
    /** @brief Reading sets the field or register. */
    Set,
    /** @brief Reading applies a configured transformation. */
    Modify,
};

/** @brief Kind of SVD write constraint applied to a field. */
enum class WriteConstraintKind : std::uint8_t
{
    /** @brief No additional write constraint. */
    None,
    /** @brief Written value must be within the inclusive minimum and maximum. */
    Range,
    /** @brief Written value must be one of the enumerated values. */
    Enumerated,
    /** @brief Written value must match the value currently read. */
    WriteAsRead,
};

/** @brief SVD constraint applied to values written to a register field. */
struct WriteConstraint
{
    /** @brief Kind of constraint to enforce. */
    WriteConstraintKind kind{ WriteConstraintKind::None };
    /** @brief Inclusive lower bound when kind is Range. */
    std::uint64_t minimum{};
    /** @brief Inclusive upper bound when kind is Range. */
    std::uint64_t maximum{};
};

/** @brief Reason a checked field write was rejected. */
enum class WriteError : std::uint8_t
{
    /** @brief Value exceeds the field's permitted numeric range. */
    ValueOutOfRange,
    /** @brief Value is not in the field's enumerated value set. */
    ValueNotEnumerated,
    /** @brief Value differs from the field's current value. */
    WriteAsReadMismatch,
};

/** @brief Error returned when a runtime register-array index is invalid. */
enum class ArrayIndexError : std::uint8_t
{
    /** @brief Index is greater than or equal to the array size. */
    OutOfBounds,
};

/** @brief Type-level set of the enumerated values accepted by a field. */
template<typename Enum, Enum... Values>
struct EnumValues
{
    /**
     * @brief Check whether an enum value belongs to the set.
     * @param value Enum value to check.
     * @return `true` when the value is present.
     */
    [[nodiscard]] static constexpr bool contains(const Enum value)
    {
        return ((value == Values) || ...);
    }

    /** @brief Accepted enum values. */
    static constexpr std::array values{ Values... };
};

/** @brief Type-level policy that accepts every value of an enum type. */
template<typename Enum>
struct AnyEnumValue
{
    /**
     * @brief Accept any value of the enum type.
     * @param value Enum value to check.
     * @return Always `true`.
     */
    [[nodiscard]] static constexpr bool contains([[maybe_unused]] const Enum value)
    {
        return true;
    }
};

/** @brief Compile-time metadata for one generated enumerated value. */
struct EnumeratedValueInfo
{
    /** @brief Generated enumerated-value name. */
    std::string_view name;
    /** @brief SVD description of the value. */
    std::string_view description;
    /** @brief Numeric value before shifting to the field position. */
    std::uint64_t value;
};

/** @brief Compile-time metadata for one generated field. */
struct FieldInfo
{
    /** @brief Generated field name. */
    std::string_view name;
    /** @brief SVD description of the field. */
    std::string_view description;
    /** @brief Least-significant field bit. */
    std::uint8_t bitOffset;
    /** @brief Field width in bits. */
    std::uint8_t bitWidth;
    /** @brief SVD access permission. */
    Access access;
    /** @brief SVD modified-write policy. */
    ModifiedWriteValue modifiedWriteValue;
    /** @brief SVD read-side-effect policy. */
    ReadAction readAction;
    /** @brief SVD write constraint. */
    WriteConstraint writeConstraint;
    /** @brief Number of enumerated values associated with the field. */
    std::size_t enumeratedValueCount;
};

/** @brief Optional write-only aliases used for atomic bit operations. */
struct AtomicAliasInfo
{
    /** @brief Address of the write-only set alias, or zero when absent. */
    std::uintptr_t set{};
    /** @brief Address of the write-only clear alias, or zero when absent. */
    std::uintptr_t clear{};
    /** @brief Address of the write-only toggle alias, or zero when absent. */
    std::uintptr_t toggle{};
};

/** @brief Compile-time metadata for one generated register. */
struct RegisterInfo
{
    /** @brief Generated register name. */
    std::string_view name;
    /** @brief SVD description of the register. */
    std::string_view description;
    /** @brief Memory-mapped base address. */
    std::uintptr_t address;
    /** @brief SVD reset value. */
    std::uint64_t resetValue;
    /** @brief Register width in bits. */
    std::uint8_t width;
    /** @brief SVD access permission. */
    Access access;
    /** @brief SVD modified-write policy. */
    ModifiedWriteValue modifiedWriteValue;
    /** @brief SVD read-side-effect policy. */
    ReadAction readAction;
    /** @brief Enclosing cluster path, if any. */
    std::string_view clusterPath;
    /** @brief Name of an alternate register, if any. */
    std::string_view alternateRegister;
    /** @brief Name of the alternate-register group, if any. */
    std::string_view alternateGroup;
    /** @brief Number of fields in the register. */
    std::size_t fieldCount;
    /** @brief Addresses of optional atomic set, clear, and toggle aliases. */
    AtomicAliasInfo atomicAliases;
    /** @brief Protection identifier, if specified. */
    std::string_view protection;
    /** @brief SVD reset mask. */
    std::uint64_t resetMask;
};

/** @brief Compile-time metadata for one generated register array. */
struct RegisterArrayInfo
{
    /** @brief Generated register-array name. */
    std::string_view name;
    /** @brief Address of the first element. */
    std::uintptr_t address;
    /** @brief Number of register elements. */
    std::size_t count;
    /** @brief Address increment between adjacent elements. */
    std::uintptr_t increment;
    /** @brief Width of each register element in bits. */
    std::uint8_t width;
    /** @brief Enclosing cluster path, if any. */
    std::string_view clusterPath;
};

/** @brief Address range declared by an SVD addressBlock element. */
struct AddressBlockInfo
{
    /** @brief Base address of the block. */
    std::uintptr_t address;
    /** @brief Size of the block in bytes. */
    std::size_t size;
    /** @brief SVD usage category for the block. */
    std::string_view usage;
};

/** @brief Interrupt metadata declared by an SVD peripheral. */
struct InterruptInfo
{
    /** @brief Interrupt name. */
    std::string_view name;
    /** @brief SVD description of the interrupt. */
    std::string_view description;
    /** @brief Interrupt number. */
    std::int32_t value;
};

/** @brief Compile-time metadata for one generated peripheral. */
struct PeripheralInfo
{
    /** @brief Generated peripheral name. */
    std::string_view name;
    /** @brief SVD description of the peripheral. */
    std::string_view description;
    /** @brief SVD group name, if specified. */
    std::string_view groupName;
    /** @brief Memory-mapped base address. */
    std::uintptr_t baseAddress;
    /** @brief Number of registers in the peripheral. */
    std::size_t registerCount;
};

}// namespace details
