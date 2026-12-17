#pragma once
#include <SvdTypes.h>
#include <cstdint>
#include <details.h>

/**
 * @brief Describes a non-enumerated SVD register field at compile time.
 *
 * The descriptor retains the field mask, access permission, and SVD read/write
 * side-effect policies without storing runtime state.
 * @tparam T Owning generated peripheral tag type.
 * @tparam BitOffset Least-significant field bit.
 * @tparam BitWidth Number of field bits.
 * @tparam Name Generated field name.
 * @tparam FieldType SVD access permission type.
 * @tparam RegisterWidth Unsigned storage type of the owning register.
 * @tparam ModifiedWrite SVD modified-write policy.
 * @tparam Read SVD read-side-effect policy.
 * @tparam Constraint SVD write constraint applied to field values.
 */
template<typename T,
  size_t BitOffset,
  size_t BitWidth,
  details::FixedString Name,
  typename FieldType = READWRITE,
  typename RegisterWidth = std::uint32_t,
  details::ModifiedWriteValue ModifiedWrite = details::ModifiedWriteValue::None,
    details::ReadAction Read = details::ReadAction::None,
    details::WriteConstraint Constraint = {}>
struct BitField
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

    /**
     * @brief Check whether a raw field value satisfies its width and SVD constraint.
     * @param value Unshifted field value to check.
     * @return `true` when the value is representable and satisfies any range constraint.
     */
    [[nodiscard]] static constexpr bool accepts(const RegisterWidth value)
    {
        const auto maximumValue = bitWidth == std::numeric_limits<RegisterWidth>::digits
                                  ? std::numeric_limits<RegisterWidth>::max()
                                  : static_cast<RegisterWidth>((RegisterWidth{ 1 } << bitWidth) - RegisterWidth{ 1 });
        if (value > maximumValue) {
            return false;
        }
        return Constraint.kind != details::WriteConstraintKind::Range
               || (value >= Constraint.minimum && value <= Constraint.maximum);
    }

    /**
     * @brief Combine two field masks.
     * @tparam U Type of the other field descriptor.
     * @param lhs Other field descriptor.
     * @return Combined register mask.
     */
    template<typename U>
        requires details::NotSameType<T, U>
    consteval auto operator|(U lhs) const
    {
        return mask | lhs.mask;
    }

    /**
     * @brief Intersect two compatible field masks.
     * @tparam U Type of the other field descriptor.
     * @param lhs Other field descriptor.
     * @return Intersected register mask.
     */
    template<typename U>
        requires details::NotSameType<T, U>
    consteval auto operator&(U lhs) const
    {
        return mask & lhs.mask;
    }
};
