#pragma once
#ifdef ENABLE_OUTPUT

#include <Output.h>
#include <array>

#endif
#include <AssignmentOperations.h>
#include <BitInfo.h>
#include <BitName.h>
#include <RegisterBackend.h>
#include <SvdTypes.h>
#include <cstdint>
#include <details.h>
#include <expected>
#include <limits>
#include <string_view>
#include <tuple>
#include <utility>

namespace details {
template<typename Field, typename... OwnedFields>
struct FieldOwnedWritable
  : std::bool_constant<((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<OwnedFields>> || ...)) && WriteConcept<decltype(std::remove_cvref_t<Field>::Type)>>
{
};

template<typename RegisterType, typename OwnedTuple, typename... Arguments>
struct FieldModifyArgumentsValidImpl : std::false_type
{
};

template<typename RegisterType, typename... OwnedFields>
struct FieldModifyArgumentsValidImpl<RegisterType, std::tuple<OwnedFields...>> : std::true_type
{
};

template<typename RegisterType, typename... OwnedFields, typename Field, typename Value, typename... Remaining>
struct FieldModifyArgumentsValidImpl<RegisterType, std::tuple<OwnedFields...>, Field, Value, Remaining...>
  : std::bool_constant<FieldOwnedWritable<Field, OwnedFields...>::value
                       && (sizeof...(Remaining) == 0U || FieldModifyArgumentsValidImpl<RegisterType, std::tuple<OwnedFields...>, Remaining...>::value)>
{
};

template<typename RegisterType, typename OwnedTuple, typename... Arguments>
concept FieldModifyArgumentsValid = FieldModifyArgumentsValidImpl<RegisterType, OwnedTuple, Arguments...>::value;

/** @brief Default critical-section policy: inline without synchronization. */
struct NoopCriticalSectionPolicy
{
    /**
     * @brief Execute an operation without adding synchronization.
     * @tparam Operation Callable to invoke.
     * @param operation Operation to execute.
     * @return The operation's result, if it returns one.
     */
    template<typename Operation>
    static decltype(auto) run(Operation &&operation) noexcept(noexcept(std::forward<Operation>(operation)()))
    {
        return std::forward<Operation>(operation)();
    }
};
}// namespace details

/**
 * @brief Type-safe view of an SVD register.
 *
 * Simulation backends initialize register state from @p ResetValue. The MMIO
 * backend accesses the volatile hardware address.
 * @tparam Backend Backend implementing register reads, writes, and reset.
 * @tparam RegisterWidth Unsigned storage type of the register.
 * @tparam BaseAddress Memory-mapped address of the hardware register.
 * @tparam ResetValue SVD reset value used by host simulation.
 * @tparam RegisterType SVD access permission type.
 * @tparam Name Generated register name.
 * @tparam RegisterModifiedWrite Register-level SVD modified-write policy.
 * @tparam RegisterReadAction Register-level SVD read-side-effect policy.
 * @tparam AtomicAliases Optional addresses for atomic set, clear, and toggle operations.
 * @tparam Fields Generated field descriptor types owned by this register.
 */
template<typename Backend,
  typename RegisterWidth,
  std::uintptr_t BaseAddress,
  RegisterWidth ResetValue,
  typename RegisterType,
  details::FixedString Name,
  details::ModifiedWriteValue RegisterModifiedWrite,
  details::ReadAction RegisterReadAction,
  details::AtomicAliasInfo AtomicAliases,
  typename... Fields>
    requires details::RegisterBackend<Backend, RegisterWidth>
class BasicRegister
{
    static constexpr bool fieldsHaveOrdinaryRead = ((Fields::readAction == details::ReadAction::None) && ...);
    static constexpr bool fieldsHaveOrdinaryWrite = ((Fields::modifiedWriteValue == details::ModifiedWriteValue::None) && ...);
    static constexpr bool readSafe = RegisterReadAction == details::ReadAction::None && fieldsHaveOrdinaryRead;
    static constexpr bool rmwSafe = readSafe && RegisterModifiedWrite == details::ModifiedWriteValue::None && fieldsHaveOrdinaryWrite;

  public:
    /**
     * @brief Replace the complete register value.
     * @param bitMask New register value.
     * @return Reference to this register.
     */
    BasicRegister &operator=(RegisterWidth bitMask)
        requires details::WriteConcept<RegisterType>
    {
        writeRaw(bitMask);
        return *this;
    }

    /**
     * @brief Perform exactly one register write without an implicit read.
     * @param registerValue Register value to write.
     */
    void writeRaw(const RegisterWidth registerValue)
        requires details::WriteConcept<RegisterType>
    {
        if constexpr (!Backend::simulated || RegisterModifiedWrite == details::ModifiedWriteValue::None || RegisterModifiedWrite == details::ModifiedWriteValue::Modify) {
            assign(registerValue);
        } else {
            const auto currentValue = value();
            if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::Clear) {
                assign(RegisterWidth{});
            } else if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::Set) {
                assign(std::numeric_limits<RegisterWidth>::max());
            } else if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::OneToClear) {
                assign(static_cast<RegisterWidth>(currentValue & ~registerValue));
            } else if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::OneToSet) {
                assign(static_cast<RegisterWidth>(currentValue | registerValue));
            } else if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::OneToToggle) {
                assign(static_cast<RegisterWidth>(currentValue ^ registerValue));
            } else if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::ZeroToClear) {
                assign(static_cast<RegisterWidth>(currentValue & registerValue));
            } else if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::ZeroToSet) {
                assign(static_cast<RegisterWidth>(currentValue | ~registerValue));
            } else if constexpr (RegisterModifiedWrite == details::ModifiedWriteValue::ZeroToToggle) {
                assign(static_cast<RegisterWidth>(currentValue ^ ~registerValue));
            }
        }
    }

    /**
     * @brief Read the register with an additional mask applied.
     * @tparam T Access type used to constrain reading.
     * @param mask Bits to retain from the register value.
     * @return Masked register value.
     */
    template<typename T = RegisterType>
        requires details::ReadConcept<T> && readSafe
    RegisterWidth operator()(const RegisterWidth mask) const
    {
        return value() & mask;
    }

    /**
     * @brief Read one field as an unshifted value when it has no read side effect.
     * @param value Generated field descriptor.
     * @return Unshifted field value.
     */
    [[nodiscard]] RegisterWidth read([[maybe_unused]] auto value) const
        requires details::ReadConcept<RegisterType> && details::ReadConcept<decltype(decltype(value)::Type)> && readSafe
                 && (decltype(value)::readAction == details::ReadAction::None)
    {
        using BitFieldType = decltype(value);
        static_assert((std::is_same_v<std::remove_cvref_t<BitFieldType>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        return (this->value() & BitFieldType::mask) >> BitFieldType::bitOffset;
    }

    /**
     * @brief Read the complete register value.
     * @return Current register value.
     */
    [[nodiscard]] RegisterWidth operator()() const
        requires details::ReadConcept<RegisterType> && readSafe
    {
        return value();
    }

    /**
     * @brief Set all bits selected by @p bitMask.
     * @param bitMask Bits to set.
     */
    void operator|=(RegisterWidth bitMask)
        requires details::ReadWriteConcept<RegisterType> && rmwSafe
    {
        assign(static_cast<RegisterWidth>(value() | bitMask));
    }

    /**
     * @brief Set selected bits using an atomic alias when available, otherwise read-modify-write.
     * @param bitMask Bits to set.
     */
    void setBits(const RegisterWidth bitMask)
        requires details::WriteConcept<RegisterType> && ((AtomicAliases.set != 0U) || (details::ReadWriteConcept<RegisterType> && rmwSafe))
    {
        if constexpr (AtomicAliases.set != 0U) {
            writeAtomicAlias(AtomicAliases.set, bitMask, details::AtomicAliasOperation::Set);
        } else {
            assign(static_cast<RegisterWidth>(value() | bitMask));
        }
    }

    /**
     * @brief Set a single-bit field.
     * @tparam Field Field descriptor type.
     * @param field Field to set.
     */
    template<typename Field>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe && details::WriteConcept<decltype(Field::Type)>
    void operator|=([[maybe_unused]] Field field)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        static_assert(field.bitWidth == 1U, "bitWidth is greater 1, please call write operation!");
        assign(static_cast<RegisterWidth>(value() | Field::mask));
    }

    /**
     * @brief Clear bits selected by @p bitMask.
     * @param bitMask Bits retained by the AND operation.
     */
    void operator&=(RegisterWidth bitMask)
        requires details::ReadWriteConcept<RegisterType> && rmwSafe
    {
        assign(static_cast<RegisterWidth>(value() & bitMask));
    }

    /**
     * @brief Clear selected bits using an atomic alias when available, otherwise read-modify-write.
     * @param bitMask Bits to clear.
     */
    void clearBits(const RegisterWidth bitMask)
        requires details::WriteConcept<RegisterType> && ((AtomicAliases.clear != 0U) || (details::ReadWriteConcept<RegisterType> && rmwSafe))
    {
        if constexpr (AtomicAliases.clear != 0U) {
            writeAtomicAlias(AtomicAliases.clear, bitMask, details::AtomicAliasOperation::Clear);
        } else {
            assign(static_cast<RegisterWidth>(value() & ~bitMask));
        }
    }

    /**
     * @brief Apply an AND operation using a single-bit field mask.
     * @tparam Field Field descriptor type.
     * @param field Field mask.
     */
    template<typename Field>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe && details::WriteConcept<decltype(Field::Type)>
    void operator&=([[maybe_unused]] Field field)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        static_assert(field.bitWidth == 1U, "bitWidth is greater 1, please call write operation!");
        assign(static_cast<RegisterWidth>(value() & Field::mask));
    }

    /**
     * @brief Toggle bits selected by @p bitMask.
     * @param bitMask Bits to toggle.
     */
    void operator^=(RegisterWidth bitMask)
        requires details::ReadWriteConcept<RegisterType> && rmwSafe
    {
        assign(static_cast<RegisterWidth>(value() ^ bitMask));
    }

    /**
     * @brief Toggle selected bits using an atomic alias when available, otherwise read-modify-write.
     * @param bitMask Bits to toggle.
     */
    void toggleBits(const RegisterWidth bitMask)
        requires details::WriteConcept<RegisterType> && ((AtomicAliases.toggle != 0U) || (details::ReadWriteConcept<RegisterType> && rmwSafe))
    {
        if constexpr (AtomicAliases.toggle != 0U) {
            writeAtomicAlias(AtomicAliases.toggle, bitMask, details::AtomicAliasOperation::Toggle);
        } else {
            assign(static_cast<RegisterWidth>(value() ^ bitMask));
        }
    }

    /**
     * @brief Set one field bit using a Cortex-M bit-band alias address.
     * @tparam Field Single-bit field descriptor type.
     * @param field Field bit to set.
     */
    template<typename Field>
        requires details::BitBandCapableBit<BaseAddress, Field::bitOffset> && details::WriteConcept<RegisterType> && details::WriteConcept<decltype(Field::Type)>
                 && (Field::bitWidth == 1U) && (std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...)
    void bitBandSet([[maybe_unused]] Field field)
    {
        constexpr auto aliasAddress = details::bitBandAliasAddress<BaseAddress, Field::bitOffset>();
        if constexpr (std::is_same_v<Backend, details::SimulationBackend>) {
            Backend::template writeBitBand<RegisterWidth>(BaseAddress, Field::mask, true, ResetValue, aliasAddress);
        } else {
            Backend::template write<std::uint32_t>(aliasAddress, 1U, 0U);
        }
    }

    /**
     * @brief Clear one field bit using a Cortex-M bit-band alias address.
     * @tparam Field Single-bit field descriptor type.
     * @param field Field bit to clear.
     */
    template<typename Field>
        requires details::BitBandCapableBit<BaseAddress, Field::bitOffset> && details::WriteConcept<RegisterType> && details::WriteConcept<decltype(Field::Type)>
                 && (Field::bitWidth == 1U) && (std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...)
    void bitBandClear([[maybe_unused]] Field field)
    {
        constexpr auto aliasAddress = details::bitBandAliasAddress<BaseAddress, Field::bitOffset>();
        if constexpr (std::is_same_v<Backend, details::SimulationBackend>) {
            Backend::template writeBitBand<RegisterWidth>(BaseAddress, Field::mask, false, ResetValue, aliasAddress);
        } else {
            Backend::template write<std::uint32_t>(aliasAddress, 0U, 0U);
        }
    }

    /**
     * @brief Read one field bit through its Cortex-M bit-band alias address.
     * @tparam Field Single-bit field descriptor type.
     * @param field Field bit to read.
     * @return Zero if the bit is clear, or one if it is set.
     */
    template<typename Field>
        requires details::BitBandCapableBit<BaseAddress, Field::bitOffset> && details::ReadConcept<RegisterType> && details::ReadConcept<decltype(Field::Type)>
                 && (Field::bitWidth == 1U) && (std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...)
    [[nodiscard]] std::uint32_t bitBandRead([[maybe_unused]] Field field) const
    {
        constexpr auto aliasAddress = details::bitBandAliasAddress<BaseAddress, Field::bitOffset>();
        if constexpr (std::is_same_v<Backend, details::SimulationBackend>) {
            return Backend::template readBitBand<RegisterWidth>(BaseAddress, Field::mask, ResetValue, aliasAddress);
        } else {
            return Backend::template read<std::uint32_t>(aliasAddress, 0U);
        }
    }

    /**
     * @brief Toggle a single-bit field.
     * @tparam Field Field descriptor type.
     * @param field Field to toggle.
     */
    template<typename Field>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe && details::WriteConcept<decltype(Field::Type)>
    void operator^=([[maybe_unused]] Field field)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        static_assert(field.bitWidth == 1U, "bitWidth is greater 1, please call write operation!");
        assign(static_cast<RegisterWidth>(value() ^ Field::mask));
    }

    /**
     * @brief Apply a selected assignment operation to a multi-bit field.
     * @tparam Field Field descriptor type.
     * @tparam Operator Assignment operation tag.
     * @param field Field to update.
     * @param value Unshifted field value.
     * @param operation Selects OR, AND, or XOR assignment.
     */
    template<typename Field, typename Operator = OrAssign>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe && details::WriteConcept<decltype(Field::Type)>
    void write(Field field, RegisterWidth value, [[maybe_unused]] Operator operation)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        static_assert(field.bitWidth > 1U, "bitWidth is equal to 1, use | or & operator!");
        if constexpr (std::is_same_v<Operator, OrAssign>) {
            assign(static_cast<RegisterWidth>(this->value() | ((value << field.bitOffset) & field.mask)));
        } else if constexpr (std::is_same_v<Operator, AndAssign>) {
            assign(static_cast<RegisterWidth>(this->value() & ((value << field.bitOffset) & field.mask)));
        } else if constexpr (std::is_same_v<Operator, ExclusiveOrAssign>) {
            assign(static_cast<RegisterWidth>(this->value() ^ ((value << field.bitOffset) & field.mask)));
        }
    }

    /**
     * @brief Replace a multi-bit field without modifying neighboring bits.
     * @tparam Field Field descriptor type.
     * @param field Field to replace.
     * @param fieldValue Unshifted replacement value.
     */
    template<typename Field>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe && details::WriteConcept<decltype(Field::Type)>
    void replace([[maybe_unused]] Field field, const RegisterWidth fieldValue)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        const auto encodedValue = static_cast<RegisterWidth>((fieldValue << Field::bitOffset) & Field::mask);
        assign(static_cast<RegisterWidth>((value() & ~Field::mask) | encodedValue));
    }

    /**
     * @brief Replace a field after checking its SVD write constraint.
     * @tparam Field Field descriptor type.
     * @param field Field to replace.
     * @param fieldValue Unshifted replacement value.
     * @return Empty success, or the violated SVD write constraint.
     */
    template<typename Field>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe && details::WriteConcept<decltype(Field::Type)>
    [[nodiscard]] std::expected<void, details::WriteError> tryReplace([[maybe_unused]] Field field, const RegisterWidth fieldValue)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        if (!Field::accepts(fieldValue)) {
            return std::unexpected(
              Field::writeConstraint.kind == details::WriteConstraintKind::Range ? details::WriteError::ValueOutOfRange : details::WriteError::ValueNotEnumerated);
        }
        if constexpr (Field::writeConstraint.kind == details::WriteConstraintKind::WriteAsRead) {
            if (read(field) != fieldValue) {
                return std::unexpected(details::WriteError::WriteAsReadMismatch);
            }
        }
        replace(field, fieldValue);
        return {};
    }

    /** @brief Replace a field with compile-time validation of a constant value. */
    template<auto Field, RegisterWidth FieldValue>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe
    void replace()
    {
        static_assert(Field.accepts(FieldValue), "Field value violates its SVD write constraint");
        replace(Field, FieldValue);
    }

    /**
     * @brief Replace an enumerated field with a generated enum value.
     * @tparam Field Enumerated field descriptor type.
     * @param field Field to replace.
     * @param fieldValue Generated enum value.
     */
    template<typename Field>
        requires details::ReadWriteConcept<RegisterType> && details::WriteConcept<decltype(Field::Type)> && requires { typename Field::EnumType; }
    void set([[maybe_unused]] Field field, const typename Field::EnumType fieldValue)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        assign(static_cast<RegisterWidth>((value() & ~Field::mask) | Field::encode(fieldValue)));
    }

    /**
     * @brief Replace an enumerated field after validating the generated value set.
     * @tparam Field Enumerated field descriptor type.
     * @param field Field to replace.
     * @param fieldValue Generated enum value.
     * @return Empty success, or `ValueNotEnumerated`.
     */
    template<typename Field>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe && details::WriteConcept<decltype(Field::Type)> && requires { typename Field::EnumType; }
    [[nodiscard]] std::expected<void, details::WriteError> trySet([[maybe_unused]] Field field, const typename Field::EnumType fieldValue)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        if (!Field::accepts(fieldValue)) {
            return std::unexpected(details::WriteError::ValueNotEnumerated);
        }
        set(field, fieldValue);
        return {};
    }

    /**
     * @brief Read and decode an enumerated field.
     * @tparam Field Enumerated field descriptor type.
     * @param field Field to read.
     * @return The decoded enum, or the unshifted raw value when it is not recognized.
     */
    template<typename Field>
        requires details::ReadConcept<RegisterType> && readSafe && requires { typename Field::EnumType; }
    [[nodiscard]] std::expected<typename Field::EnumType, RegisterWidth> readEnum([[maybe_unused]] Field field) const
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        return Field::decode(read(field));
    }

    /**
     * @brief Issue a write-one-to-clear command for an SVD field.
     * @tparam Field Field descriptor type.
     * @param field Field to clear.
     */
    template<typename Field>
        requires details::WriteConcept<RegisterType> && details::WriteConcept<decltype(Field::Type)>
                 && (Field::modifiedWriteValue == details::ModifiedWriteValue::Clear || Field::modifiedWriteValue == details::ModifiedWriteValue::OneToClear
                     || Field::modifiedWriteValue == details::ModifiedWriteValue::ZeroToClear || AtomicAliases.clear != 0U)
                 && (std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...)
    void clear([[maybe_unused]] Field field)
    {
        if constexpr (AtomicAliases.clear != 0U) {
            writeAtomicAlias(AtomicAliases.clear, Field::mask, details::AtomicAliasOperation::Clear);
        } else {
            command<Field, details::ModifiedWriteValue::OneToClear>();
        }
    }

    /**
     * @brief Issue a write-one-to-set command for an SVD field.
     * @tparam Field Field descriptor type.
     * @param field Field to set.
     */
    template<typename Field>
        requires details::WriteConcept<RegisterType> && details::WriteConcept<decltype(Field::Type)>
                 && (Field::modifiedWriteValue == details::ModifiedWriteValue::Set || Field::modifiedWriteValue == details::ModifiedWriteValue::OneToSet
                     || Field::modifiedWriteValue == details::ModifiedWriteValue::ZeroToSet || AtomicAliases.set != 0U)
                 && (std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...)
    void set([[maybe_unused]] Field field)
    {
        if constexpr (AtomicAliases.set != 0U) {
            writeAtomicAlias(AtomicAliases.set, Field::mask, details::AtomicAliasOperation::Set);
        } else {
            command<Field, details::ModifiedWriteValue::OneToSet>();
        }
    }

    /**
     * @brief Issue a write-one-to-toggle command for an SVD field.
     * @tparam Field Field descriptor type.
     * @param field Field to toggle.
     */
    template<typename Field>
        requires details::WriteConcept<RegisterType> && details::WriteConcept<decltype(Field::Type)>
                 && (Field::modifiedWriteValue == details::ModifiedWriteValue::OneToToggle || Field::modifiedWriteValue == details::ModifiedWriteValue::ZeroToToggle
                     || AtomicAliases.toggle != 0U)
                 && (std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...)
    void toggle([[maybe_unused]] Field field)
    {
        if constexpr (AtomicAliases.toggle != 0U) {
            writeAtomicAlias(AtomicAliases.toggle, Field::mask, details::AtomicAliasOperation::Toggle);
        } else {
            command<Field, details::ModifiedWriteValue::OneToToggle>();
        }
    }

    /**
     * @brief Issue a field write whose SVD policy is `modify`.
     * @tparam Field Field descriptor type with the `modify` policy.
     * @param field Field to update.
     * @param fieldValue Unshifted field value.
     */
    template<typename Field>
        requires details::WriteConcept<RegisterType> && details::WriteConcept<decltype(Field::Type)> && (Field::modifiedWriteValue == details::ModifiedWriteValue::Modify)
    void writeModified([[maybe_unused]] Field field, const RegisterWidth fieldValue)
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        const auto encodedValue = static_cast<RegisterWidth>((fieldValue << Field::bitOffset) & Field::mask);
        if constexpr (Backend::simulated) {
            assign(static_cast<RegisterWidth>((value() & ~Field::mask) | encodedValue));
        } else {
            assign(encodedValue);
        }
    }

    /**
     * @brief Read a field once and apply all SVD read side effects in simulation.
     * @tparam Field Field descriptor type.
     * @param field Field to read.
     * @return Unshifted field value read from the register.
     */
    template<typename Field>
        requires details::ReadConcept<RegisterType> && details::ReadConcept<decltype(Field::Type)>
    [[nodiscard]] RegisterWidth readWithAction([[maybe_unused]] Field field) const
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        const auto registerValue = value();
        applyReadActions(registerValue);
        return static_cast<RegisterWidth>((registerValue & Field::mask) >> Field::bitOffset);
    }

    /**
     * @brief Read a field whose SVD readAction clears it.
     * @tparam Field Field descriptor type.
     * @param field Field to read.
     * @return Unshifted field value before the SVD side effect.
     */
    template<typename Field>
        requires details::ReadConcept<RegisterType> && details::ReadConcept<decltype(Field::Type)> && (Field::readAction == details::ReadAction::Clear)
    [[nodiscard]] RegisterWidth readAndClear([[maybe_unused]] Field field) const
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        return readWithAction(field);
    }

    /**
     * @brief Apply a caller-provided read-modify-write transformation.
     * @tparam Operation Callable accepting the current register value or a reference to it.
     * @param operation Transformation applied to the current register value.
     */
    template<typename Operation>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe
    void modify(Operation &&operation)
    {
        if constexpr (std::is_invocable_v<Operation &, RegisterWidth &>) {
            auto updatedValue = value();
            if constexpr (std::is_void_v<std::invoke_result_t<Operation &, RegisterWidth &>>) {
                std::forward<Operation>(operation)(updatedValue);
                assign(updatedValue);
            } else {
                assign(static_cast<RegisterWidth>(std::forward<Operation>(operation)(updatedValue)));
            }
        } else if constexpr (std::is_invocable_v<Operation &, RegisterWidth>) {
            assign(static_cast<RegisterWidth>(std::forward<Operation>(operation)(value())));
        } else {
            static_assert(std::is_invocable_v<Operation &, RegisterWidth>, "modify() operation must accept the register value");
        }
    }

    /**
     * @brief Coalesce multiple field assignments into one read and one write.
     * @tparam Field First field descriptor type.
     * @tparam FieldValue Type of the first unshifted field value.
     * @tparam Arguments Remaining field/value pairs.
     * @param field First field to update.
     * @param fieldValue Value assigned to the first field.
     * @param arguments Additional field/value pairs.
     */
    template<typename Field, typename FieldValue, typename... Arguments>
        requires details::ReadWriteConcept<RegisterType> && rmwSafe
                 && details::FieldModifyArgumentsValid<RegisterType, std::tuple<std::remove_cvref_t<Fields>...>, Field, FieldValue, Arguments...>
    void modify([[maybe_unused]] Field field, const FieldValue fieldValue, Arguments &&...arguments)
    {
        auto updatedValue = value();
        applyModifiedField(updatedValue, field, static_cast<RegisterWidth>(fieldValue));
        if constexpr (sizeof...(Arguments) > 0U) {
            applyModifiedFields(updatedValue, std::forward<Arguments>(arguments)...);
        }
        assign(updatedValue);
    }

    /**
     * @brief Write a register once in simulation and issue one write to MMIO.
     * @param registerValue Register value to write.
     */
    void writeOnce(const RegisterWidth registerValue)
        requires std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONLY> || std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONCE>
                 || std::is_same_v<std::remove_cvref_t<RegisterType>, READWRITEONCE>
    {
        assign(registerValue);
    }

    /**
     * @brief Build a write-only register value from reset defaults and field values.
     * @tparam Field First field descriptor type.
     * @tparam FieldValue Type of the first unshifted field value.
     * @tparam Arguments Remaining field/value pairs.
     * @param field First field to update.
     * @param fieldValue Value assigned to the first field.
     * @param arguments Additional field/value pairs.
     */
    template<typename Field, typename FieldValue, typename... Arguments>
        requires std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONLY>
                 && details::FieldModifyArgumentsValid<RegisterType, std::tuple<std::remove_cvref_t<Fields>...>, Field, FieldValue, Arguments...>
    void writeOnce(Field field, const FieldValue fieldValue, Arguments &&...arguments)
    {
        auto registerValue = ResetValue;
        applyModifiedField(registerValue, field, static_cast<RegisterWidth>(fieldValue));
        if constexpr (sizeof...(Arguments) > 0U) {
            applyModifiedFields(registerValue, std::forward<Arguments>(arguments)...);
        }
        assign(registerValue);
    }

    /** @brief C++-style alias for writeOnce(). @param registerValue Register value to write. */
    void write_once(const RegisterWidth registerValue)
        requires std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONLY> || std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONCE>
                 || std::is_same_v<std::remove_cvref_t<RegisterType>, READWRITEONCE>
    {
        writeOnce(registerValue);
    }

    /**
     * @brief C++-style field/value alias for writeOnce().
     * @tparam Field First field descriptor type.
     * @tparam FieldValue Type of the first unshifted field value.
     * @tparam Arguments Remaining field/value pairs.
     * @param field First field to update.
     * @param fieldValue Value assigned to the first field.
     * @param arguments Additional field/value pairs.
     */
    template<typename Field, typename FieldValue, typename... Arguments>
        requires std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONLY>
                 && details::FieldModifyArgumentsValid<RegisterType, std::tuple<std::remove_cvref_t<Fields>...>, Field, FieldValue, Arguments...>
    void write_once(Field field, const FieldValue fieldValue, Arguments &&...arguments)
    {
        writeOnce(field, fieldValue, std::forward<Arguments>(arguments)...);
    }

    /**
     * @brief Run an operation as one logical register transaction.
     * @tparam Policy Critical-section policy wrapping the operation.
     * @tparam Operation Callable accepting this register or no arguments.
     * @param operation Operation to execute.
     * @return The operation's result, if it returns one.
     */
    template<typename Policy = details::NoopCriticalSectionPolicy, typename Operation>
    decltype(auto) criticalSection(Operation &&operation)
    {
        if constexpr (std::is_invocable_v<Operation &, BasicRegister &>) {
            return Policy::template run<>([&] { return std::forward<Operation>(operation)(*this); });
        } else if constexpr (std::is_invocable_v<Operation &>) {
            return Policy::template run<>([&] { return std::forward<Operation>(operation)(); });
        } else {
            static_assert(
              std::is_invocable_v<Operation &, BasicRegister &> || std::is_invocable_v<Operation &>, "criticalSection() operation must accept this register or no arguments");
        }
    }

    /**
     * @brief C++-style alias for criticalSection().
     * @tparam Policy Critical-section policy wrapping the operation.
     * @tparam Operation Callable accepting this register or no arguments.
     * @param operation Operation to execute.
     * @return The operation's result, if it returns one.
     */
    template<typename Policy = details::NoopCriticalSectionPolicy, typename Operation>
    decltype(auto) critical_section(Operation &&operation)
    {
        return criticalSection<Policy>(std::forward<Operation>(operation));
    }

    /** @brief Restore the SVD reset value in host simulation builds. */
    void reset()
    {
        Backend::template reset<RegisterWidth>(BaseAddress, ResetValue);
    }

    /**
     * @brief Inspect host simulation state without applying hardware side effects.
     * @return Current simulated register value.
     */
    [[nodiscard]] RegisterWidth peek() const
        requires Backend::simulated
    {
        if constexpr (requires { Backend::template peek<RegisterWidth>(BaseAddress, ResetValue); }) {
            return Backend::template peek<RegisterWidth>(BaseAddress, ResetValue);
        } else {
            return value();
        }
    }

    /**
     * @brief Configure simulation behavior for SVD `readAction=modify`.
     * @param hook Function that computes the value after a simulated read action.
     */
    void setReadModifyHook(RegisterWidth (*hook)(RegisterWidth, RegisterWidth))
        requires Backend::simulated && requires { Backend::template setReadModifyHook<RegisterWidth>(BaseAddress, hook); }
    {
        Backend::template setReadModifyHook<RegisterWidth>(BaseAddress, hook);
    }

    /** @brief Print a register field map when `ENABLE_OUTPUT` is enabled. */
    void dump()
    {
#ifdef ENABLE_OUTPUT
        using namespace std::string_view_literals;
        if constexpr (sizeof...(Fields) > 0) {
            constexpr auto horizontalLine = "|{:-^41}|\n"sv;
            constexpr auto bitContentSingleWidth = "|{0:^20}{1:^20} | <-- Bit {2}\n"sv;
            constexpr auto bitContentMultipleWidth = "|{0:^20}{1:^20} | <-- Bit {2} - {3}\n"sv;
            details::print("Register name: {:^12}\n", name);
            std::array<BitInfo, std::numeric_limits<RegisterWidth>::digits> bitInfos;
            std::apply(
              [&](auto &...) {
                  ((bitInfos[Fields::bitOffset] = BitInfo{ Fields::bitWidth, details::TypeMap.getValue(&typeid(Fields::Type)).value(), BitName{ Fields::name } }), ...);
              },
              bitInfos);
            size_t offset = 0;
            for (auto iter = bitInfos.begin(); iter != bitInfos.end(); ++iter, ++offset) {
                details::print(horizontalLine, "");
                if (iter->bitWidth > 1) {
                    details::print(bitContentMultipleWidth, iter->name, iter->type, offset, offset + iter->bitWidth - 1);
                } else {
                    details::print(bitContentSingleWidth, iter->name, iter->type, offset);
                }
                for (size_t i = 1; i < iter->bitWidth; i++) {
                    ++offset;
                    ++iter;
                    details::print("|{0:^40} |\n", "");
                }
            }
            details::print(horizontalLine, "");
        }
#endif
    }

  private:
    void writeAtomicAlias(const std::uintptr_t aliasAddress, const RegisterWidth bitMask, const details::AtomicAliasOperation operation)
    {
        if constexpr (std::is_same_v<Backend, details::SimulationBackend>) {
            Backend::template writeAtomicAlias<RegisterWidth>(BaseAddress, aliasAddress, bitMask, ResetValue, operation);
        } else {
            Backend::template write<RegisterWidth>(aliasAddress, bitMask, RegisterWidth{});
        }
    }

    [[nodiscard]] RegisterWidth value() const
    {
        return Backend::template read<RegisterWidth>(BaseAddress, ResetValue);
    }

    void assign(const RegisterWidth registerValue)
    {
        if constexpr (Backend::simulated && (std::is_same_v<RegisterType, WRITEONCE> || std::is_same_v<RegisterType, READWRITEONCE>)) {
            Backend::template writeOnce<RegisterWidth>(BaseAddress, registerValue, ResetValue);
        } else {
            Backend::template write<RegisterWidth>(BaseAddress, registerValue, ResetValue);
        }
    }

    template<typename Field>
    void applyModifiedField(RegisterWidth &updatedValue, [[maybe_unused]] Field field, const RegisterWidth fieldValue)
    {
        using FieldType = std::remove_cvref_t<Field>;
        static_assert((std::is_same_v<FieldType, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        static_assert(details::WriteConcept<decltype(FieldType::Type)>, "Field is read-only");
        const auto encodedValue = static_cast<RegisterWidth>((fieldValue << FieldType::bitOffset) & FieldType::mask);
        updatedValue = static_cast<RegisterWidth>((updatedValue & ~FieldType::mask) | encodedValue);
    }

    template<typename Field, typename... Remaining>
    void applyModifiedFields(RegisterWidth &updatedValue, Field field, const RegisterWidth fieldValue, Remaining &&...remaining)
    {
        applyModifiedField(updatedValue, field, fieldValue);
        if constexpr (sizeof...(Remaining) > 0U) {
            applyModifiedFields(updatedValue, std::forward<Remaining>(remaining)...);
        }
    }

    template<typename Field, details::ModifiedWriteValue Effect>
    void command()
    {
        static_assert((std::is_same_v<std::remove_cvref_t<Field>, std::remove_cvref_t<Fields>> || ...), "Bitfield not defined for register");
        if constexpr (Backend::simulated) {
            const auto currentValue = value();
            if constexpr (Effect == details::ModifiedWriteValue::OneToClear) {
                assign(static_cast<RegisterWidth>(currentValue & ~Field::mask));
            } else if constexpr (Effect == details::ModifiedWriteValue::OneToSet) {
                assign(static_cast<RegisterWidth>(currentValue | Field::mask));
            } else {
                assign(static_cast<RegisterWidth>(currentValue ^ Field::mask));
            }
        } else if constexpr (Field::modifiedWriteValue == details::ModifiedWriteValue::ZeroToClear || Field::modifiedWriteValue == details::ModifiedWriteValue::ZeroToSet
                             || Field::modifiedWriteValue == details::ModifiedWriteValue::ZeroToToggle) {
            assign(static_cast<RegisterWidth>(~Field::mask));
        } else {
            assign(static_cast<RegisterWidth>(Field::mask));
        }
    }

    void applyReadActions([[maybe_unused]] const RegisterWidth registerValue) const
    {
        if constexpr (Backend::simulated) {
            auto updatedValue = registerValue;
            if constexpr (RegisterReadAction == details::ReadAction::Clear) {
                updatedValue = RegisterWidth{};
            } else if constexpr (RegisterReadAction == details::ReadAction::Set) {
                updatedValue = std::numeric_limits<RegisterWidth>::max();
            } else if constexpr (RegisterReadAction == details::ReadAction::Modify) {
                updatedValue = Backend::template applyReadModify<RegisterWidth>(BaseAddress, updatedValue, std::numeric_limits<RegisterWidth>::max());
            }
            (
              [&] {
                  if constexpr (Fields::readAction == details::ReadAction::Clear) {
                      updatedValue = static_cast<RegisterWidth>(updatedValue & ~Fields::mask);
                  } else if constexpr (Fields::readAction == details::ReadAction::Set) {
                      updatedValue = static_cast<RegisterWidth>(updatedValue | Fields::mask);
                  } else if constexpr (Fields::readAction == details::ReadAction::Modify) {
                      updatedValue = Backend::template applyReadModify<RegisterWidth>(BaseAddress, updatedValue, Fields::mask);
                  }
              }(),
              ...);
            Backend::template write<RegisterWidth>(BaseAddress, updatedValue, ResetValue);
        }
    }

    static constexpr std::string_view name{ static_cast<std::string_view>(Name) };
};

/**
 * @brief Register alias using the configured default backend and no register-level side effects.
 * @tparam RegisterWidth Unsigned storage type of the register.
 * @tparam BaseAddress Memory-mapped address of the register.
 * @tparam ResetValue SVD reset value used by host simulation.
 * @tparam RegisterType SVD access permission type.
 * @tparam Name Generated register name.
 * @tparam Fields Generated field descriptor types owned by this register.
 */
template<typename RegisterWidth, std::uintptr_t BaseAddress, RegisterWidth ResetValue, typename RegisterType, details::FixedString Name, typename... Fields>
using Register = BasicRegister<details::DefaultRegisterBackend,
  RegisterWidth,
  BaseAddress,
  ResetValue,
  RegisterType,
  Name,
  details::ModifiedWriteValue::None,
  details::ReadAction::None,
  details::AtomicAliasInfo{},
  Fields...>;

/**
 * @brief Register alias retaining register-level SVD side-effect policies.
 * @tparam RegisterWidth Unsigned storage type of the register.
 * @tparam BaseAddress Memory-mapped address of the register.
 * @tparam ResetValue SVD reset value used by host simulation.
 * @tparam RegisterType SVD access permission type.
 * @tparam Name Generated register name.
 * @tparam RegisterModifiedWrite Register-level SVD modified-write policy.
 * @tparam RegisterReadAction Register-level SVD read-side-effect policy.
 * @tparam AtomicAliases Optional addresses for atomic set, clear, and toggle operations.
 * @tparam Fields Generated field descriptor types owned by this register.
 */
template<typename RegisterWidth,
  std::uintptr_t BaseAddress,
  RegisterWidth ResetValue,
  typename RegisterType,
  details::FixedString Name,
  details::ModifiedWriteValue RegisterModifiedWrite,
  details::ReadAction RegisterReadAction,
  details::AtomicAliasInfo AtomicAliases = {},
  typename... Fields>
using PolicyRegister =
  BasicRegister<details::DefaultRegisterBackend, RegisterWidth, BaseAddress, ResetValue, RegisterType, Name, RegisterModifiedWrite, RegisterReadAction, AtomicAliases, Fields...>;
