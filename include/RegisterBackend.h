#pragma once

#include <concepts>
#include <cstdint>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

namespace details {

/** @brief Volatile memory-mapped register backend. */
struct MmioBackend
{
    static constexpr bool simulated = false;

    template<typename RegisterWidth>
    using ReadModifyHook = RegisterWidth (*)(RegisterWidth, RegisterWidth);

    template<typename RegisterWidth>
    [[nodiscard]] static RegisterWidth read(const std::uintptr_t address, [[maybe_unused]] const RegisterWidth resetValue)
    {
        return *reinterpret_cast<volatile const RegisterWidth *>(address);
    }

    template<typename RegisterWidth>
    static void write(const std::uintptr_t address, const RegisterWidth value, [[maybe_unused]] const RegisterWidth resetValue)
    {
        *reinterpret_cast<volatile RegisterWidth *>(address) = value;
    }

    template<typename RegisterWidth>
    static void reset([[maybe_unused]] const std::uintptr_t address, [[maybe_unused]] const RegisterWidth resetValue)
    {
    }

    template<typename RegisterWidth>
    static void setReadModifyHook([[maybe_unused]] const std::uintptr_t address, [[maybe_unused]] const ReadModifyHook<RegisterWidth> hook)
    {
    }
};

/** @brief Address-keyed host backend shared by register aliases and runtime array views. */
struct SimulationBackend
{
    static constexpr bool simulated = true;

    template<typename RegisterWidth>
    [[nodiscard]] static RegisterWidth read(const std::uintptr_t address, const RegisterWidth resetValue)
    {
        return storage<RegisterWidth>().try_emplace(address, resetValue).first->second;
    }

    template<typename RegisterWidth>
    static void write(const std::uintptr_t address, const RegisterWidth value, const RegisterWidth resetValue)
    {
        storage<RegisterWidth>().try_emplace(address, resetValue).first->second = value;
    }

    template<typename RegisterWidth>
    static void writeOnce(const std::uintptr_t address, const RegisterWidth value, const RegisterWidth resetValue)
    {
        if (writtenOnce<RegisterWidth>().insert(address).second) {
            write(address, value, resetValue);
        }
    }

    template<typename RegisterWidth>
    static void reset(const std::uintptr_t address, const RegisterWidth resetValue)
    {
        storage<RegisterWidth>()[address] = resetValue;
        writtenOnce<RegisterWidth>().erase(address);
    }

    static void resetAll()
    {
        storage<std::uint8_t>().clear();
        storage<std::uint16_t>().clear();
        storage<std::uint32_t>().clear();
        storage<std::uint64_t>().clear();
        writtenOnce<std::uint8_t>().clear();
        writtenOnce<std::uint16_t>().clear();
        writtenOnce<std::uint32_t>().clear();
        writtenOnce<std::uint64_t>().clear();
        readModifyHooks<std::uint8_t>().clear();
        readModifyHooks<std::uint16_t>().clear();
        readModifyHooks<std::uint32_t>().clear();
        readModifyHooks<std::uint64_t>().clear();
    }

    template<typename RegisterWidth>
    using ReadModifyHook = RegisterWidth (*)(RegisterWidth, RegisterWidth);

    template<typename RegisterWidth>
    static void setReadModifyHook(const std::uintptr_t address, const ReadModifyHook<RegisterWidth> hook)
    {
        readModifyHooks<RegisterWidth>()[address] = hook;
    }

    template<typename RegisterWidth>
    [[nodiscard]] static RegisterWidth applyReadModify(const std::uintptr_t address,
      const RegisterWidth value,
      const RegisterWidth affectedMask)
    {
        const auto iterator = readModifyHooks<RegisterWidth>().find(address);
        return iterator == readModifyHooks<RegisterWidth>().end() ? value : iterator->second(value, affectedMask);
    }

  private:
    template<typename RegisterWidth>
    [[nodiscard]] static std::unordered_map<std::uintptr_t, RegisterWidth> &storage()
    {
        static std::unordered_map<std::uintptr_t, RegisterWidth> values;
        return values;
    }

    template<typename RegisterWidth>
    [[nodiscard]] static std::unordered_map<std::uintptr_t, ReadModifyHook<RegisterWidth>> &readModifyHooks()
    {
        static std::unordered_map<std::uintptr_t, ReadModifyHook<RegisterWidth>> hooks;
        return hooks;
    }

    template<typename RegisterWidth>
    [[nodiscard]] static std::unordered_set<std::uintptr_t> &writtenOnce()
    {
        static std::unordered_set<std::uintptr_t> addresses;
        return addresses;
    }
};

#ifdef TYPESAFE_REGISTER_MMIO
using DefaultRegisterBackend = MmioBackend;
#else
using DefaultRegisterBackend = SimulationBackend;
#endif

template<typename Backend, typename RegisterWidth>
concept RegisterBackend = requires(std::uintptr_t address, RegisterWidth value) {
    { Backend::simulated } -> std::convertible_to<bool>;
    { Backend::template read<RegisterWidth>(address, value) } -> std::same_as<RegisterWidth>;
    Backend::template write<RegisterWidth>(address, value, value);
    Backend::template reset<RegisterWidth>(address, value);
};

}// namespace details
