#pragma once
#include <SvdTypes.h>
#include <cstdint>
#include <details.h>
#include <expected>
#include <utility>

/**
 * @brief Describes an SVD field whose values are represented by an enum.
 *
 * @tparam Enum The generated enum class containing unshifted field values.
 * @tparam BitOffset Least-significant field bit.
 * @tparam BitWidth Number of field bits.
 * @tparam Name Generated field name.
 * @tparam FieldType SVD access permission type.
 * @tparam RegisterWidth Unsigned storage type of the owning register.
 * @tparam ModifiedWrite SVD modified-write policy.
 * @tparam Read SVD read-side-effect policy.
 * @tparam Constraint SVD write constraint applied to field values.
 * @tparam Values Type-level set of allowed enum values.
 */
template<typename Enum,
  size_t BitOffset,
  size_t BitWidth,
  details::FixedString Name,
  typename FieldType = READWRITE,
  typename RegisterWidth = std::uint32_t,
  details::ModifiedWriteValue ModifiedWrite = details::ModifiedWriteValue::None,
  details::ReadAction Read = details::ReadAction::None,
  details::WriteConstraint Constraint = {},
  typename Values = details::AnyEnumValue<Enum>>
struct EnumeratedField
{
    static_assert(std::is_unsigned_v<RegisterWidth>, "Register width must be an unsigned integral type");
    static_assert(BitOffset <= std::numeric_limits<RegisterWidth>::digits && BitWidth <= std::numeric_limits<RegisterWidth>::digits - BitOffset,
      "Bit field exceeds register width");

    /** @brief Least-significant bit of the field. */
    static constexpr auto bitOffset = BitOffset;
    /** @brief Width of the field in bits. */
    static constexpr auto bitWidth = BitWidth;
    /** @brief Register-width mask covering the field. */
    static constexpr auto mask = details::getMask<RegisterWidth>(BitOffset, BitWidth);
    /** @brief SVD modified-write policy for the field. */
    static constexpr auto modifiedWriteValue = ModifiedWrite;
    /** @brief SVD read-side-effect policy for the field. */
    static constexpr auto readAction = Read;
    /** @brief SVD constraint applied to values written to the field. */
    static constexpr auto writeConstraint = Constraint;
    /** @brief Generated field name. */
    static constexpr std::string_view name{ static_cast<std::string_view>(Name) };
    /** @brief SVD access permission type. */
    constexpr static FieldType Type{};
    /** @brief Enum type used to represent field values. */
    using EnumType = Enum;

    /**
     * @brief Check whether an enum value satisfies the field's width, constraint, and value set.
     * @param value Enum value to check.
     * @return `true` when the value is accepted by this field.
     */
    [[nodiscard]] static constexpr bool accepts(const Enum value)
    {
      const auto rawValue = static_cast<RegisterWidth>(std::to_underlying(value));
      const auto maximumValue = bitWidth == std::numeric_limits<RegisterWidth>::digits
                    ? std::numeric_limits<RegisterWidth>::max()
                    : static_cast<RegisterWidth>((RegisterWidth{ 1 } << bitWidth) - RegisterWidth{ 1 });
      const bool inRange = rawValue <= maximumValue && (Constraint.kind != details::WriteConstraintKind::Range
                                || (rawValue >= Constraint.minimum && rawValue <= Constraint.maximum));
      return inRange && Values::contains(value);
    }

    /**
     * @brief Encode an unshifted enum value at this field's bit position.
     * @param value Generated enum value to encode.
     * @return Masked register-width value.
     */
    [[nodiscard]] static constexpr RegisterWidth encode(const Enum value)
    {
        return static_cast<RegisterWidth>((std::to_underlying(value) << bitOffset) & mask);
    }

    /**
     * @brief Decode an unshifted raw field value.
     * @param value Raw field value to decode.
     * @return The matching enum value, or the original raw value if it is not in the allowed set.
     */
    [[nodiscard]] static constexpr std::expected<Enum, RegisterWidth> decode(const RegisterWidth value)
    {
      const auto decoded = static_cast<Enum>(value);
      if (!Values::contains(decoded)) {
        return std::unexpected(value);
      }
      return decoded;
    }
};
