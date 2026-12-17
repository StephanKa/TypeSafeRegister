#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

namespace details {

template<typename... Types>
struct TypeList
{
    static constexpr std::size_t size = sizeof...(Types);

    template<typename Type>
    static constexpr bool contains = (std::is_same_v<Type, Types> || ...);
};

/** @brief Access permission declared by an SVD register or field. */
enum class Access : std::uint8_t
{
    ReadOnly,
    WriteOnly,
    ReadWrite,
    WriteOnce,
    ReadWriteOnce,
};

/** @brief Write side effect declared by an SVD modifiedWriteValues element. */
enum class ModifiedWriteValue : std::uint8_t
{
    None,
    Clear,
    Set,
    Modify,
    OneToClear,
    OneToSet,
    OneToToggle,
    ZeroToClear,
    ZeroToSet,
    ZeroToToggle,
};

/** @brief Read side effect declared by an SVD readAction element. */
enum class ReadAction : std::uint8_t
{
    None,
    Clear,
    Set,
    Modify,
};

enum class WriteConstraintKind : std::uint8_t
{
    None,
    Range,
    Enumerated,
    WriteAsRead,
};

struct WriteConstraint
{
    WriteConstraintKind kind{ WriteConstraintKind::None };
    std::uint64_t minimum{};
    std::uint64_t maximum{};
};

enum class WriteError : std::uint8_t
{
    ValueOutOfRange,
    ValueNotEnumerated,
    WriteAsReadMismatch,
};

enum class ArrayIndexError : std::uint8_t
{
    OutOfBounds,
};

template<typename Enum, Enum... Values>
struct EnumValues
{
    [[nodiscard]] static constexpr bool contains(const Enum value)
    {
        return ((value == Values) || ...);
    }

    static constexpr std::array values{ Values... };
};

template<typename Enum>
struct AnyEnumValue
{
    [[nodiscard]] static constexpr bool contains([[maybe_unused]] const Enum value)
    {
        return true;
    }
};

/** @brief Compile-time metadata for one generated enumerated value. */
struct EnumeratedValueInfo
{
    std::string_view name;
    std::string_view description;
    std::uint64_t value;
};

/** @brief Compile-time metadata for one generated field. */
struct FieldInfo
{
    std::string_view name;
    std::string_view description;
    std::uint8_t bitOffset;
    std::uint8_t bitWidth;
    Access access;
    ModifiedWriteValue modifiedWriteValue;
    ReadAction readAction;
    WriteConstraint writeConstraint;
    std::size_t enumeratedValueCount;
};

/** @brief Optional write-only aliases used for atomic bit operations. */
struct AtomicAliasInfo
{
    std::uintptr_t set{};
    std::uintptr_t clear{};
    std::uintptr_t toggle{};
};

/** @brief Compile-time metadata for one generated register. */
struct RegisterInfo
{
    std::string_view name;
    std::string_view description;
    std::uintptr_t address;
    std::uint64_t resetValue;
    std::uint8_t width;
    Access access;
    ModifiedWriteValue modifiedWriteValue;
    ReadAction readAction;
    std::string_view clusterPath;
    std::string_view alternateRegister;
    std::string_view alternateGroup;
    std::size_t fieldCount;
    AtomicAliasInfo atomicAliases;
    std::string_view protection;
    std::uint64_t resetMask;
};

/** @brief Compile-time metadata for one generated register array. */
struct RegisterArrayInfo
{
    std::string_view name;
    std::uintptr_t address;
    std::size_t count;
    std::uintptr_t increment;
    std::uint8_t width;
    std::string_view clusterPath;
};

/** @brief Address range declared by an SVD addressBlock element. */
struct AddressBlockInfo
{
    std::uintptr_t address;
    std::size_t size;
    std::string_view usage;
};

/** @brief Interrupt metadata declared by an SVD peripheral. */
struct InterruptInfo
{
    std::string_view name;
    std::string_view description;
    std::int32_t value;
};

/** @brief Compile-time metadata for one generated peripheral. */
struct PeripheralInfo
{
    std::string_view name;
    std::string_view description;
    std::string_view groupName;
    std::uintptr_t baseAddress;
    std::size_t registerCount;
};

}// namespace details
