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
/** @brief Whether an address lies in a Cortex-M bit-band region. */
concept BitBandCapableAddress = (Address >= 0x20000000U && Address < 0x20100000U) || (Address >= 0x40000000U && Address < 0x40100000U);

template<std::uintptr_t Address, std::size_t Bit>
/** @brief Whether a bit lies within a Cortex-M bit-band-capable address range. */
concept BitBandCapableBit = BitBandCapableAddress<Address> && (Bit < 32) && BitBandCapableAddress<Address + Bit / 8>;

/** @brief Atomic operation applied through a bit alias. */
enum class AtomicAliasOperation : std::uint8_t
{
    /** @brief Set the selected bit. */
    Set,
    /** @brief Clear the selected bit. */
    Clear,
    /** @brief Toggle the selected bit. */
    Toggle,
};

/**
 * @brief Compute the Cortex-M bit-band alias address for a register bit.
 * @tparam Address Register address.
 * @tparam Bit Zero-based bit index.
 * @return Address of the bit's alias word.
 */
template<std::uintptr_t Address, std::size_t Bit>
    requires BitBandCapableBit<Address, Bit>
[[nodiscard]] consteval std::uintptr_t bitBandAliasAddress()
{
    constexpr std::uintptr_t regionBase = Address < 0x40000000U ? 0x20000000U : 0x40000000U;
    constexpr std::uintptr_t aliasBase = Address < 0x40000000U ? 0x22000000U : 0x42000000U;
    constexpr std::uintptr_t bitAddress = Address + Bit / 8;
    return aliasBase + (bitAddress - regionBase) * 32 + (Bit % 8) * 4;
}

/** @brief Kind of operation recorded by the simulation backend. */
enum class SimulatedAccessKind : std::uint8_t
{
    /** @brief Read operation. */
    Read,
    /** @brief Write operation. */
    Write,
};

/** @brief One recorded read or write performed by the simulation backend. */
struct SimulatedAccess
{
    /** @brief Whether this record represents a read or a write. */
    SimulatedAccessKind kind;
    /** @brief Register or alias address accessed. */
    std::uintptr_t address;
    /** @brief Value observed or written. */
    std::uint64_t value;
    /** @brief Access width in bits. */
    std::uint8_t width;
    /** @brief Zero-based order of this access in the current log. */
    std::size_t order;
};

/** @brief Volatile memory-mapped register backend. */
struct MmioBackend
{
    /** @brief Indicates that this backend performs real memory-mapped I/O. */
    static constexpr bool simulated = false;

    /** @brief Hook signature retained for backend-interface compatibility. */
    template<typename RegisterWidth>
    using ReadModifyHook = RegisterWidth (*)(RegisterWidth, RegisterWidth);

    /**
     * @brief Read a register through a volatile memory-mapped access.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Memory-mapped register address.
     * @param resetValue Unused by the MMIO backend.
     * @return The value read from the hardware address.
     */
    template<typename RegisterWidth>
    [[nodiscard]] static RegisterWidth read(const std::uintptr_t address, [[maybe_unused]] const RegisterWidth resetValue)
    {
        return *reinterpret_cast<volatile const RegisterWidth *>(address);
    }

    /**
     * @brief Write a register through a volatile memory-mapped access.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Memory-mapped register address.
     * @param value Value to write.
     * @param resetValue Unused by the MMIO backend.
     */
    template<typename RegisterWidth>
    static void write(const std::uintptr_t address, const RegisterWidth value, [[maybe_unused]] const RegisterWidth resetValue)
    {
        *reinterpret_cast<volatile RegisterWidth *>(address) = value;
    }

    /**
     * @brief Do nothing; resetting hardware is not performed by the MMIO backend.
     * @param address Hardware register address, unused by this backend.
     * @param resetValue Reset value, unused by this backend.
     */
    template<typename RegisterWidth>
    static void reset([[maybe_unused]] const std::uintptr_t address, [[maybe_unused]] const RegisterWidth resetValue)
    {}

    /**
     * @brief Ignore a simulation-only read-modify hook.
     * @param address Hardware register address, unused by this backend.
     * @param hook Hook function, unused by this backend.
     */
    template<typename RegisterWidth>
    static void setReadModifyHook([[maybe_unused]] const std::uintptr_t address, [[maybe_unused]] const ReadModifyHook<RegisterWidth> hook)
    {}
};

/** @brief Address-keyed host backend shared by register aliases and runtime array views. */
struct SimulationBackend
{
    /** @brief Indicates that this backend simulates register state on the host. */
    static constexpr bool simulated = true;
    /** @brief Maximum number of accesses retained in the log. */
    static constexpr std::size_t accessLogCapacity = 1024;
    /** @brief Maximum number of values accepted by a configured read sequence. */
    static constexpr std::size_t readSequenceCapacity = 64;

    /** @brief Hook signature for transforming simulated writes. */
    template<typename RegisterWidth>
    using WriteHook = RegisterWidth (*)(RegisterWidth, RegisterWidth);

    /**
     * @brief Read a simulated register, initializing it from its reset value if needed.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param resetValue Initial value for an uninitialized register.
     * @return The simulated register value.
     */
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

    /**
     * @brief Inspect a simulated register without recording a bus read.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param resetValue Initial value for an uninitialized register.
     * @return The stored value, or the reset value if the register is uninitialized.
     */
    template<typename RegisterWidth>
    [[nodiscard]] static RegisterWidth peek(const std::uintptr_t address, const RegisterWidth resetValue)
    {
        const auto &registerStorage = storage<RegisterWidth>();
        const auto iterator = registerStorage.find(address);
        return iterator == registerStorage.end() ? resetValue : iterator->second;
    }

    /**
     * @brief Write a simulated register, applying any configured write hook.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param value Value to write.
     * @param resetValue Initial value for an uninitialized register.
     */
    template<typename RegisterWidth>
    static void write(const std::uintptr_t address, const RegisterWidth value, const RegisterWidth resetValue)
    {
        auto &currentValue = storage<RegisterWidth>().try_emplace(address, resetValue).first->second;
        recordAccess(SimulatedAccessKind::Write, address, value);
        const auto hook = writeHooks<RegisterWidth>().find(address);
        currentValue = hook == writeHooks<RegisterWidth>().end() ? value : hook->second(currentValue, value);
    }

    /**
     * @brief Record a write and modify the simulated register only on its first write.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param value Value to write.
     * @param resetValue Initial value for an uninitialized register.
     */
    template<typename RegisterWidth>
    static void writeOnce(const std::uintptr_t address, const RegisterWidth value, const RegisterWidth resetValue)
    {
        if (writtenOnce<RegisterWidth>().insert(address).second) {
            write(address, value, resetValue);
        } else {
            recordAccess(SimulatedAccessKind::Write, address, value);
        }
    }

    /**
     * @brief Restore one simulated register and clear its write-once state.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param resetValue Value to restore.
     */
    template<typename RegisterWidth>
    static void reset(const std::uintptr_t address, const RegisterWidth resetValue)
    {
        storage<RegisterWidth>()[address] = resetValue;
        writtenOnce<RegisterWidth>().erase(address);
    }

    /** @brief Clear all simulated register values, hooks, sequences, and access records. */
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

    /**
     * @brief Return a read-only view of the recorded accesses.
     * @return Access records in operation order, up to the log capacity.
     */
    [[nodiscard]] static std::span<const SimulatedAccess> accesses()
    {
        return { accessLog().data(), accessCount() };
    }

    /** @brief Clear recorded accesses and reset the log-overflow flag. */
    static void clearAccessLog()
    {
        accessCount() = 0;
        accessLogOverflowed() = false;
    }

    /**
     * @brief Check whether an access was omitted because the log reached capacity.
     * @return `true` if the access log overflowed since it was last cleared.
     */
    [[nodiscard]] static bool hasAccessLogOverflowed()
    {
        return accessLogOverflowed();
    }

    /**
     * @brief Configure consecutive values returned by simulated reads.
     * @tparam RegisterWidth Unsigned register storage type.
     * @tparam Count Number of values, limited to readSequenceCapacity.
     * @param address Register address.
     * @param values Values returned in order; the final value repeats after the sequence ends.
     */
    template<typename RegisterWidth, std::size_t Count>
        requires(Count > 0 && Count <= readSequenceCapacity)
    static void setReadSequence(const std::uintptr_t address, const std::array<RegisterWidth, Count> &values)
    {
        auto &sequence = readSequences<RegisterWidth>()[address];
        sequence.size = Count;
        sequence.next = 0;
        std::copy(values.begin(), values.end(), sequence.values.begin());
    }

    /**
     * @brief Remove a configured read sequence.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     */
    template<typename RegisterWidth>
    static void clearReadSequence(const std::uintptr_t address)
    {
        readSequences<RegisterWidth>().erase(address);
    }

    /**
     * @brief Configure a function applied to simulated writes at an address.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param hook Hook receiving the current and requested values, or null to remove it.
     */
    template<typename RegisterWidth>
    static void setWriteHook(const std::uintptr_t address, const WriteHook<RegisterWidth> hook)
    {
        if (hook == nullptr) {
            writeHooks<RegisterWidth>().erase(address);
        } else {
            writeHooks<RegisterWidth>()[address] = hook;
        }
    }

    /**
     * @brief Remove a configured write hook.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     */
    template<typename RegisterWidth>
    static void clearWriteHook(const std::uintptr_t address)
    {
        writeHooks<RegisterWidth>().erase(address);
    }

    /**
     * @brief Read one simulated bit through its alias address and record the access.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param registerAddress Address of the underlying register.
     * @param bitMask Mask of the selected bit.
     * @param resetValue Initial value for an uninitialized register.
     * @param aliasAddress Address used for the simulated alias access.
     * @return Zero if the bit is clear, or one if it is set.
     */
    template<typename RegisterWidth>
    [[nodiscard]] static std::uint32_t
      readBitBand(const std::uintptr_t registerAddress, const RegisterWidth bitMask, const RegisterWidth resetValue, const std::uintptr_t aliasAddress)
    {
        const auto value = storage<RegisterWidth>().try_emplace(registerAddress, resetValue).first->second;
        const auto bitValue = (value & bitMask) == 0 ? 0U : 1U;
        recordAccess(SimulatedAccessKind::Read, aliasAddress, bitValue);
        return bitValue;
    }

    /**
     * @brief Set or clear one simulated bit through its alias address.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param registerAddress Address of the underlying register.
     * @param bitMask Mask of the selected bit.
     * @param set Whether to set the bit; false clears it.
     * @param resetValue Initial value for an uninitialized register.
     * @param aliasAddress Address used for the simulated alias access.
     */
    template<typename RegisterWidth>
    static void writeBitBand(const std::uintptr_t registerAddress, const RegisterWidth bitMask, const bool set, const RegisterWidth resetValue, const std::uintptr_t aliasAddress)
    {
        recordAccess(SimulatedAccessKind::Write, aliasAddress, set ? 1U : 0U);
        auto &value = storage<RegisterWidth>().try_emplace(registerAddress, resetValue).first->second;
        value = set ? static_cast<RegisterWidth>(value | bitMask) : static_cast<RegisterWidth>(value & ~bitMask);
    }

    /**
     * @brief Apply an atomic set, clear, or toggle to a simulated register.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param registerAddress Address of the underlying register.
     * @param aliasAddress Address used for the simulated alias access.
     * @param bitMask Mask of the bits to change.
     * @param resetValue Initial value for an uninitialized register.
     * @param operation Atomic operation to apply.
     */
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

    /** @brief Hook signature for simulated read-action transformations. */
    template<typename RegisterWidth>
    using ReadModifyHook = RegisterWidth (*)(RegisterWidth, RegisterWidth);

    /**
     * @brief Configure a hook for simulated SVD read-action modifications.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param hook Hook receiving the current value and affected mask.
     */
    template<typename RegisterWidth>
    static void setReadModifyHook(const std::uintptr_t address, const ReadModifyHook<RegisterWidth> hook)
    {
        readModifyHooks<RegisterWidth>()[address] = hook;
    }

    /**
     * @brief Apply the configured read-modify hook, if present.
     * @tparam RegisterWidth Unsigned register storage type.
     * @param address Register address.
     * @param value Current register value.
     * @param affectedMask Bits affected by the read action.
     * @return The transformed value, or @p value when no hook is configured.
     */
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
/** @brief Backend selected for Register and RegisterArray in MMIO builds. */
using DefaultRegisterBackend = MmioBackend;
#else
/** @brief Backend selected for Register and RegisterArray in host builds. */
using DefaultRegisterBackend = SimulationBackend;
#endif

template<typename Backend, typename RegisterWidth>
/** @brief Backend interface required by register and register-array templates. */
concept RegisterBackend = requires(std::uintptr_t address, RegisterWidth value) {
    { Backend::simulated } -> std::convertible_to<bool>;
    { Backend::template read<RegisterWidth>(address, value) } -> std::same_as<RegisterWidth>;
    Backend::template write<RegisterWidth>(address, value, value);
    Backend::template reset<RegisterWidth>(address, value);
};

}// namespace details
