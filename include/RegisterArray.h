#pragma once

#include <Register.h>
#include <cstddef>
#include <expected>

template<typename Backend, typename RegisterWidth, typename RegisterType>
    requires details::RegisterBackend<Backend, RegisterWidth>
class RuntimeRegisterRef
{
  public:
    constexpr RuntimeRegisterRef(const std::uintptr_t address, const RegisterWidth resetValue) : address_{ address }, resetValue_{ resetValue }
    {}

    [[nodiscard]] RegisterWidth read() const
        requires details::ReadConcept<RegisterType>
    {
        return Backend::template read<RegisterWidth>(address_, resetValue_);
    }

    void write(const RegisterWidth value)
        requires details::WriteConcept<RegisterType>
    {
        if constexpr (Backend::simulated && (std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONCE> || std::is_same_v<std::remove_cvref_t<RegisterType>, READWRITEONCE>)) {
            Backend::template writeOnce<RegisterWidth>(address_, value, resetValue_);
        } else {
            Backend::template write<RegisterWidth>(address_, value, resetValue_);
        }
    }

    void reset()
    {
        Backend::template reset<RegisterWidth>(address_, resetValue_);
    }

    [[nodiscard]] constexpr std::uintptr_t address() const
    {
        return address_;
    }

  private:
    std::uintptr_t address_;
    RegisterWidth resetValue_;
};

/**
 * @brief Represents an SVD register array with compile-time checked indices.
 *
 * @tparam Count Number of registers in the array.
 * @tparam Increment Address distance between adjacent elements.
 * @tparam RegisterWidth Unsigned storage type of one array element.
 * @tparam BaseAddress Address of element zero.
 * @tparam ResetValue SVD reset value used by host simulation.
 * @tparam RegisterType SVD access permission type.
 * @tparam Name Generated register name.
 * @tparam Fields Generated field descriptor types.
 */
template<typename Backend,
  typename RegisterWidth,
  std::uintptr_t BaseAddress,
  RegisterWidth ResetValue,
  typename RegisterType,
  details::FixedString Name,
  std::size_t Count,
  std::uintptr_t Increment,
  typename... Fields>
    requires details::RegisterBackend<Backend, RegisterWidth>
class BasicRegisterArray
{
  public:
    template<std::size_t Index>
        requires(Index < Count)
    /**
     * @brief Return the register at compile-time index @p Index.
     * @tparam Index Zero-based array index, constrained to `Index < Count`.
     * @return Reference to the selected register instance.
     */
    [[nodiscard]] static BasicRegister<Backend,
      RegisterWidth,
      BaseAddress + (Index * Increment),
      ResetValue,
      RegisterType,
      Name,
      details::ModifiedWriteValue::None,
      details::ReadAction::None,
      details::AtomicAliasInfo{},
      Fields...> &at()
    {
        static BasicRegister<Backend,
          RegisterWidth,
          BaseAddress + (Index * Increment),
          ResetValue,
          RegisterType,
          Name,
          details::ModifiedWriteValue::None,
          details::ReadAction::None,
          details::AtomicAliasInfo{},
          Fields...>
          instance;
        return instance;
    }

    /** @brief Return a checked runtime-indexed register reference. */
    [[nodiscard]] static std::expected<RuntimeRegisterRef<Backend, RegisterWidth, RegisterType>, details::ArrayIndexError> at(const std::size_t index)
    {
        if (index >= Count) {
            return std::unexpected(details::ArrayIndexError::OutOfBounds);
        }
        return RuntimeRegisterRef<Backend, RegisterWidth, RegisterType>{ BaseAddress + (index * Increment), ResetValue };
    }

    /**
     * @brief Return the number of registers represented by this array.
     * @return Number of generated array elements.
     */
    [[nodiscard]] static consteval std::size_t size()
    {
        return Count;
    }
};

template<typename RegisterWidth,
  std::uintptr_t BaseAddress,
  RegisterWidth ResetValue,
  typename RegisterType,
  details::FixedString Name,
  std::size_t Count,
  std::uintptr_t Increment,
  typename... Fields>
using RegisterArray = BasicRegisterArray<details::DefaultRegisterBackend, RegisterWidth, BaseAddress, ResetValue, RegisterType, Name, Count, Increment, Fields...>;
