#pragma once

#include <Register.h>
#include <cstddef>
#include <expected>

/**
 * @brief Runtime-address register reference used for dynamic array indexing.
 * @tparam Backend Backend implementing register reads, writes, and reset.
 * @tparam RegisterWidth Unsigned storage type of the register.
 * @tparam RegisterType SVD access permission type.
 */
template<typename Backend, typename RegisterWidth, typename RegisterType>
    requires details::RegisterBackend<Backend, RegisterWidth>
class RuntimeRegisterRef
{
  public:
    /**
     * @brief Construct a reference to a register address.
     * @param address Memory-mapped register address.
     * @param resetValue SVD reset value used by host simulation.
     */
    constexpr RuntimeRegisterRef(const std::uintptr_t address, const RegisterWidth resetValue) : address_{ address }, resetValue_{ resetValue }
    {}

    /**
     * @brief Read the referenced register when its access type permits reading.
     * @return The current register value.
     */
    [[nodiscard]] RegisterWidth read() const
        requires details::ReadConcept<RegisterType>
    {
        return Backend::template read<RegisterWidth>(address_, resetValue_);
    }

    /**
     * @brief Write the referenced register when its access type permits writing.
     * @param value Register value to write.
     */
    void write(const RegisterWidth value)
        requires details::WriteConcept<RegisterType>
    {
        if constexpr (Backend::simulated && (std::is_same_v<std::remove_cvref_t<RegisterType>, WRITEONCE> || std::is_same_v<std::remove_cvref_t<RegisterType>, READWRITEONCE>)) {
            Backend::template writeOnce<RegisterWidth>(address_, value, resetValue_);
        } else {
            Backend::template write<RegisterWidth>(address_, value, resetValue_);
        }
    }

    /** @brief Reset the referenced register through the backend; MMIO leaves hardware unchanged. */
    void reset()
    {
        Backend::template reset<RegisterWidth>(address_, resetValue_);
    }

    /**
     * @brief Return the referenced register's address.
     * @return Memory-mapped address of the referenced register.
     */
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
 * @tparam Backend Backend implementing register reads, writes, and reset.
 * @tparam RegisterWidth Unsigned storage type of one array element.
 * @tparam BaseAddress Address of element zero.
 * @tparam ResetValue SVD reset value used by host simulation.
 * @tparam RegisterType SVD access permission type.
 * @tparam Name Generated register name.
 * @tparam Count Number of registers in the array.
 * @tparam Increment Address distance between adjacent elements.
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
    /**
     * @brief Return the register at compile-time index @p Index.
     * @tparam Index Zero-based array index, constrained to `Index < Count`.
     * @return Reference to the selected register instance.
     */
    template<std::size_t Index>
        requires(Index < Count)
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

    /**
     * @brief Return a checked runtime-indexed register reference.
     * @param index Zero-based array index.
     * @return A reference for a valid index, or `OutOfBounds`.
     */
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

/**
 * @brief Register array alias using the configured default backend.
 * @tparam RegisterWidth Unsigned storage type of each register.
 * @tparam BaseAddress Address of element zero.
 * @tparam ResetValue SVD reset value used by host simulation.
 * @tparam RegisterType SVD access permission type.
 * @tparam Name Generated register name.
 * @tparam Count Number of registers in the array.
 * @tparam Increment Address distance between adjacent elements.
 * @tparam Fields Generated field descriptor types.
 */
template<typename RegisterWidth,
  std::uintptr_t BaseAddress,
  RegisterWidth ResetValue,
  typename RegisterType,
  details::FixedString Name,
  std::size_t Count,
  std::uintptr_t Increment,
  typename... Fields>
using RegisterArray = BasicRegisterArray<details::DefaultRegisterBackend, RegisterWidth, BaseAddress, ResetValue, RegisterType, Name, Count, Increment, Fields...>;
