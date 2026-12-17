#pragma once

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

namespace details {

template<std::uintptr_t Address>
concept BitBandCapableAddress = (Address >= 0x20000000U && Address < 0x20100000U) || (Address >= 0x40000000U && Address < 0x40100000U);

template<std::uintptr_t Address, std::size_t Bit>
concept BitBandCapableBit = BitBandCapableAddress<Address> && (Bit < 32) && BitBandCapableAddress<Address + Bit / 8>;

enum class AtomicAliasOperation : std::uint8_t
{
    Set,
    Clear,
    Toggle,
};

template<std::uintptr_t Address, std::size_t Bit>
    requires BitBandCapableBit<Address, Bit>
[[nodiscard]] consteval std::uintptr_t bitBandAliasAddress()
{
    constexpr std::uintptr_t regionBase = Address < 0x40000000U ? 0x20000000U : 0x40000000U;
    constexpr std::uintptr_t aliasBase = Address < 0x40000000U ? 0x22000000U : 0x42000000U;
    constexpr std::uintptr_t bitAddress = Address + Bit / 8;
    return aliasBase + (bitAddress - regionBase) * 32 + (Bit % 8) * 4;
}

enum class SimulatedAccessKind : std::uint8_t
{
    Read,
    Write,
};

struct SimulatedAccess
{
    SimulatedAccessKind kind;
    std::uintptr_t address;
    std::uint64_t value;
    std::uint8_t width;
    std::size_t order;
};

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
    {}

    template<typename RegisterWidth>
    static void setReadModifyHook([[maybe_unused]] const std::uintptr_t address, [[maybe_unused]] const ReadModifyHook<RegisterWidth> hook)
    {}
};

/** @brief Address-keyed host backend shared by register aliases and runtime array views. */
struct SimulationBackend
{
    static constexpr bool simulated = true;
    static constexpr std::size_t accessLogCapacity = 1024;
    static constexpr std::size_t readSequenceCapacity = 64;

    template<typename RegisterWidth>
    using WriteHook = RegisterWidth (*)(RegisterWidth, RegisterWidth);

    template<typename RegisterWidth>
    [[nodiscard]] static RegisterWidth read(const std::uintptr_t address, const RegisterWidth resetValue)
    {
        auto &value = storage<RegisterWidth>().try_emplace(address, resetValue).first->second;
        const auto sequence = readSequences<RegisterWidth>().find(address);
        if (sequence != readSequences<RegisterWidth>().end() && sequence->second.size > 0) {
            const auto sequenceIndex = sequence->second.next < sequence->second.size ? sequence->second.next++ : sequence->second.size - 1;
            value = sequence->second.values[sequenceIndex];
        }
        recordAccess(SimulatedAccessKind::Read, address, value);
        return value;
    }

    template<typename RegisterWidth>
    static void write(const std::uintptr_t address, const RegisterWidth value, const RegisterWidth resetValue)
    {
        auto &currentValue = storage<RegisterWidth>().try_emplace(address, resetValue).first->second;
        recordAccess(SimulatedAccessKind::Write, address, value);
        const auto hook = writeHooks<RegisterWidth>().find(address);
        currentValue = hook == writeHooks<RegisterWidth>().end() ? value : hook->second(currentValue, value);
    }

    template<typename RegisterWidth>
    static void writeOnce(const std::uintptr_t address, const RegisterWidth value, const RegisterWidth resetValue)
    {
        if (writtenOnce<RegisterWidth>().insert(address).second) {
            write(address, value, resetValue);
        } else {
            recordAccess(SimulatedAccessKind::Write, address, value);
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
        readSequences<std::uint8_t>().clear();
        readSequences<std::uint16_t>().clear();
        readSequences<std::uint32_t>().clear();
        readSequences<std::uint64_t>().clear();
        writeHooks<std::uint8_t>().clear();
        writeHooks<std::uint16_t>().clear();
        writeHooks<std::uint32_t>().clear();
        writeHooks<std::uint64_t>().clear();
        accessCount() = 0;
        accessLogOverflowed() = false;
    }

    [[nodiscard]] static std::span<const SimulatedAccess> accesses()
    {
        return { accessLog().data(), accessCount() };
    }

    static void clearAccessLog()
    {
        accessCount() = 0;
        accessLogOverflowed() = false;
    }

    [[nodiscard]] static bool hasAccessLogOverflowed()
    {
        return accessLogOverflowed();
    }

    template<typename RegisterWidth, std::size_t Count>
        requires(Count > 0 && Count <= readSequenceCapacity)
    static void setReadSequence(const std::uintptr_t address, const std::array<RegisterWidth, Count> &values)
    {
        auto &sequence = readSequences<RegisterWidth>()[address];
        sequence.size = Count;
        sequence.next = 0;
        std::copy(values.begin(), values.end(), sequence.values.begin());
    }

    template<typename RegisterWidth>
    static void clearReadSequence(const std::uintptr_t address)
    {
        readSequences<RegisterWidth>().erase(address);
    }

    template<typename RegisterWidth>
    static void setWriteHook(const std::uintptr_t address, const WriteHook<RegisterWidth> hook)
    {
        if (hook == nullptr) {
            writeHooks<RegisterWidth>().erase(address);
        } else {
            writeHooks<RegisterWidth>()[address] = hook;
        }
    }

    template<typename RegisterWidth>
    static void clearWriteHook(const std::uintptr_t address)
    {
        writeHooks<RegisterWidth>().erase(address);
    }

    template<typename RegisterWidth>
    [[nodiscard]] static std::uint32_t
      readBitBand(const std::uintptr_t registerAddress, const RegisterWidth bitMask, const RegisterWidth resetValue, const std::uintptr_t aliasAddress)
    {
        const auto value = storage<RegisterWidth>().try_emplace(registerAddress, resetValue).first->second;
        const auto bitValue = (value & bitMask) == 0 ? 0U : 1U;
        recordAccess(SimulatedAccessKind::Read, aliasAddress, bitValue);
        return bitValue;
    }

    template<typename RegisterWidth>
    static void writeBitBand(const std::uintptr_t registerAddress, const RegisterWidth bitMask, const bool set, const RegisterWidth resetValue, const std::uintptr_t aliasAddress)
    {
        recordAccess(SimulatedAccessKind::Write, aliasAddress, set ? 1U : 0U);
        auto &value = storage<RegisterWidth>().try_emplace(registerAddress, resetValue).first->second;
        value = set ? static_cast<RegisterWidth>(value | bitMask) : static_cast<RegisterWidth>(value & ~bitMask);
    }

    template<typename RegisterWidth>
    static void writeAtomicAlias(const std::uintptr_t registerAddress,
      const std::uintptr_t aliasAddress,
      const RegisterWidth bitMask,
      const RegisterWidth resetValue,
      const AtomicAliasOperation operation)
    {
        recordAccess(SimulatedAccessKind::Write, aliasAddress, bitMask);
        auto &value = storage<RegisterWidth>().try_emplace(registerAddress, resetValue).first->second;
        if (operation == AtomicAliasOperation::Set) {
            value = static_cast<RegisterWidth>(value | bitMask);
        } else if (operation == AtomicAliasOperation::Clear) {
            value = static_cast<RegisterWidth>(value & ~bitMask);
        } else {
            value = static_cast<RegisterWidth>(value ^ bitMask);
        }
    }

    template<typename RegisterWidth>
    using ReadModifyHook = RegisterWidth (*)(RegisterWidth, RegisterWidth);

    template<typename RegisterWidth>
    static void setReadModifyHook(const std::uintptr_t address, const ReadModifyHook<RegisterWidth> hook)
    {
        readModifyHooks<RegisterWidth>()[address] = hook;
    }

    template<typename RegisterWidth>
    [[nodiscard]] static RegisterWidth applyReadModify(const std::uintptr_t address, const RegisterWidth value, const RegisterWidth affectedMask)
    {
        const auto iterator = readModifyHooks<RegisterWidth>().find(address);
        return iterator == readModifyHooks<RegisterWidth>().end() ? value : iterator->second(value, affectedMask);
    }

  private:
    template<typename RegisterWidth>
    struct ReadSequence
    {
        std::array<RegisterWidth, readSequenceCapacity> values{};
        std::size_t size{};
        std::size_t next{};
    };

    static void recordAccess(const SimulatedAccessKind kind, const std::uintptr_t address, const auto value)
    {
        if (accessCount() == accessLogCapacity) {
            accessLogOverflowed() = true;
            return;
        }
        accessLog()[accessCount()] = SimulatedAccess{
            kind,
            address,
            static_cast<std::uint64_t>(value),
            static_cast<std::uint8_t>(sizeof(value) * 8),
            accessCount(),
        };
        ++accessCount();
    }

    [[nodiscard]] static std::array<SimulatedAccess, accessLogCapacity> &accessLog()
    {
        static std::array<SimulatedAccess, accessLogCapacity> log{};
        return log;
    }

    [[nodiscard]] static std::size_t &accessCount()
    {
        static std::size_t count{};
        return count;
    }

    [[nodiscard]] static bool &accessLogOverflowed()
    {
        static bool overflowed{};
        return overflowed;
    }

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

    template<typename RegisterWidth>
    [[nodiscard]] static std::unordered_map<std::uintptr_t, ReadSequence<RegisterWidth>> &readSequences()
    {
        static std::unordered_map<std::uintptr_t, ReadSequence<RegisterWidth>> sequences;
        return sequences;
    }

    template<typename RegisterWidth>
    [[nodiscard]] static std::unordered_map<std::uintptr_t, WriteHook<RegisterWidth>> &writeHooks()
    {
        static std::unordered_map<std::uintptr_t, WriteHook<RegisterWidth>> hooks;
        return hooks;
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
