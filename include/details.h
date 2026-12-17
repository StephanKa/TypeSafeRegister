#pragma once
#include <BitType.h>
#include <CompileTimeMap.h>
#include <array>
#include <limits>
#include <map>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <typeindex>

/** @brief Access marker for SVD registers or fields that permit reads only. */
struct READONLY
{
};

/** @brief Access marker for SVD registers or fields that permit writes only. */
struct WRITEONLY
{
};

/** @brief Access marker for SVD registers or fields that permit one write. */
struct WRITEONCE
{
};

/** @brief Access marker for registers or fields that permit reads and writes. */
struct READWRITE
  : READONLY
  , WRITEONLY
{
};

/** @brief Access marker for registers or fields that permit reads and one write. */
struct READWRITEONCE
    : READONLY
    , WRITEONCE
{
};

namespace details {
template<typename T>
concept WriteConcept = std::is_same_v<std::remove_cvref_t<T>, READWRITE> || std::is_same_v<std::remove_cvref_t<T>, WRITEONLY>
                       || std::is_same_v<std::remove_cvref_t<T>, WRITEONCE> || std::is_same_v<std::remove_cvref_t<T>, READWRITEONCE>;

template<typename T>
concept ReadConcept = std::is_same_v<std::remove_cvref_t<T>, READWRITE> || std::is_same_v<std::remove_cvref_t<T>, READONLY>
                      || std::is_same_v<std::remove_cvref_t<T>, READWRITEONCE>;

template<typename T>
concept ReadWriteConcept = ReadConcept<T> && WriteConcept<T>;

template<typename T, typename U>
concept NotSameType = !std::is_same_v<std::remove_cvref_t<T>, U> && std::is_class_v<std::remove_cvref_t<T>> && std::is_class_v<U>;

/**
 * @brief Create a mask covering a bit range in an unsigned register type.
 * @tparam Type Unsigned register storage type.
 * @param bitOffset Least-significant bit of the range.
 * @param bitWidth Number of bits in the range.
 * @return Mask with the selected bits set.
 * @throws std::out_of_range When the range exceeds the type's width.
 */
template<typename Type>
[[nodiscard]] constexpr Type getMask(const std::size_t bitOffset, const std::size_t bitWidth)
{
    static_assert(std::is_unsigned_v<Type>, "Register masks require an unsigned integral type");

    constexpr auto digits = std::numeric_limits<Type>::digits;
    if (bitOffset > digits || bitWidth > digits - bitOffset) {
        throw std::out_of_range("Bit field exceeds register width");
    }
    if (bitWidth == 0U) {
        return Type{ 0 };
    }

    const auto unshiftedMask = bitWidth == digits ? std::numeric_limits<Type>::max() : static_cast<Type>((Type{ 1 } << bitWidth) - Type{ 1 });
    return static_cast<Type>(unshiftedMask << bitOffset);
}

/**
 * @brief Compile-time fixed string used as a non-type template argument.
 * @tparam N Number of characters, excluding the stored trailing null.
 */
template<unsigned N>
struct FixedString
{
    /** @brief Character storage, including a trailing null character. */
    std::array<char, N + 1> buf{};

    /**
     * @brief Copy N characters from a string literal.
     * @param input Null-terminated source string with at least N characters.
     */
    consteval FixedString(char const *input)
    {
        std::copy_n(input, N, buf.data());
    }

    /**
     * @brief Convert the stored characters to a non-owning string view.
     * @return View of the N stored characters.
     */
    [[nodiscard]] explicit constexpr operator std::string_view() const
    {
        return { buf.data(), N };
    }
};

/**
 * @brief Deduce FixedString length from a string literal.
 * @tparam N Size of the source character array, including its null terminator.
 */
template<unsigned N>
FixedString(const char (&)[N]) -> FixedString<N - 1>;

#ifdef ENABLE_OUTPUT
using namespace std::string_view_literals;

constexpr auto TypeMap = CompileTimeMap<const std::type_info *, BitType>(Element{ .key = &typeid(READONLY), .value = BitType{ "R"sv } },
  Element{ .key = &typeid(WRITEONLY), .value = BitType{ "W"sv } },
    Element{ .key = &typeid(READWRITE), .value = BitType{ "R/W"sv } },
    Element{ .key = &typeid(WRITEONCE), .value = BitType{ "W1"sv } },
    Element{ .key = &typeid(READWRITEONCE), .value = BitType{ "R/W1"sv } });
#endif

}// namespace details
