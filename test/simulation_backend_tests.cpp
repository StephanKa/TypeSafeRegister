#include <DCMI.hpp>
#include <RegisterBackend.h>
#include <algorithm>
#include <array>
#include <catch2/catch_all.hpp>

namespace {

using ModelA = DCMI::Peripheral<DCMI::base_address>;
using ModelB = DCMI::Peripheral<DCMI::base_address + 0x10000U>;
using RegisterA = ModelA::CR;
using RegisterB = ModelB::CR;
struct BitBandTestTag
{
};
using BitBandTestField = BitField<BitBandTestTag, 2, 1, "READY">;
using BitBandBoundaryField = BitField<BitBandTestTag, 8, 1, "NEXT_BYTE">;
using BitBandRegister = Register<std::uint32_t, 0x40000000U, 0U, READWRITE, "BITBAND", BitBandTestField>;
using NonBitBandRegister = Register<std::uint32_t, 0x100U, 0U, READWRITE, "NON_BITBAND", BitBandTestField>;
using BitBandBoundaryRegister = Register<std::uint32_t, 0x200fffffU, 0U, READWRITE, "BITBAND_BOUNDARY", BitBandBoundaryField>;

struct AliasRecordingBackend
{
    static constexpr bool simulated = false;
    static inline std::uintptr_t lastAddress{};
    static inline std::uint32_t lastValue{};

    template<typename RegisterWidth>
    static RegisterWidth read(std::uintptr_t, RegisterWidth)
    {
        return static_cast<RegisterWidth>(lastValue);
    }

    template<typename RegisterWidth>
    static void write(std::uintptr_t address, RegisterWidth value, RegisterWidth)
    {
        lastAddress = address;
        lastValue = static_cast<std::uint32_t>(value);
    }

    template<typename RegisterWidth>
    static void reset(std::uintptr_t, RegisterWidth)
    {}
};

using AliasRegister = BasicRegister<AliasRecordingBackend,
  std::uint32_t,
  0x5000U,
  0U,
  READWRITE,
  "ALIAS",
  details::ModifiedWriteValue::None,
  details::ReadAction::None,
  details::AtomicAliasInfo{ 0x5004U, 0x5008U, 0x500cU },
  BitBandTestField>;
using SimulatedAliasRegister = BasicRegister<details::SimulationBackend,
  std::uint32_t,
  0x6000U,
  0U,
  READWRITE,
  "SIMULATED_ALIAS",
  details::ModifiedWriteValue::None,
  details::ReadAction::None,
  details::AtomicAliasInfo{ 0x6004U, 0x6008U, 0x600cU },
  BitBandTestField>;

std::uint32_t clearWrittenBits(const std::uint32_t currentValue, const std::uint32_t writtenValue)
{
    return currentValue & ~writtenValue;
}

bool expect_write(const std::uintptr_t address, const std::uint64_t value)
{
    const auto accesses = details::SimulationBackend::accesses();
    return std::ranges::any_of(accesses, [address, value](const details::SimulatedAccess &access) {
        return access.kind == details::SimulatedAccessKind::Write && access.address == address && access.value == value;
    });
}

template<typename RegisterType>
concept SupportsBitBandWrite = requires(RegisterType &reg) { reg.bitBandSet(BitBandTestField{}); };

}// namespace

static_assert(ModelA::Registers::contains<RegisterA>);
static_assert(!ModelA::Registers::contains<RegisterB>);
static_assert(ModelA::contains(DCMI::base_address));
static_assert(!ModelA::contains(DCMI::base_address + 0x10000U));
static_assert(SupportsBitBandWrite<BitBandRegister>);
static_assert(!SupportsBitBandWrite<NonBitBandRegister>);
static_assert(!SupportsBitBandWrite<BitBandBoundaryRegister>);
static_assert(details::bitBandAliasAddress<0x40000000U, 2U>() == 0x42000008U);
static_assert(details::bitBandAliasAddress<0x20000000U, 2U>() == 0x22000008U);

TEST_CASE("Peripheral models isolate register storage by base address", "[peripheral-model]")
{
    details::SimulationBackend::resetAll();
    RegisterA registerA;
    RegisterB registerB;
    registerA.reset();
    registerB.reset();

    registerA.writeRaw(0x12U);
    registerB.writeRaw(0x34U);

    REQUIRE(registerA.peek() == 0x12U);
    REQUIRE(registerB.peek() == 0x34U);
}

TEST_CASE("Simulation backend records ordered access and injected reads", "[simulation-backend]")
{
    details::SimulationBackend::resetAll();
    RegisterA reg;
    reg.reset();
    details::SimulationBackend::clearAccessLog();
    details::SimulationBackend::setReadSequence<std::uint32_t>(DCMI::base_address, std::array<std::uint32_t, 3>{ 0U, 0U, 1U });

    REQUIRE(reg.peek() == 0U);
    REQUIRE(reg() == 0U);
    REQUIRE(reg() == 0U);
    REQUIRE(reg() == 1U);

    const auto accesses = details::SimulationBackend::accesses();
    REQUIRE(accesses.size() == 3U);
    REQUIRE(accesses[0].kind == details::SimulatedAccessKind::Read);
    REQUIRE(accesses[0].address == DCMI::base_address);
    REQUIRE(accesses[2].value == 1U);
    REQUIRE(accesses[2].order == 2U);
    REQUIRE_FALSE(details::SimulationBackend::hasAccessLogOverflowed());
}

TEST_CASE("Simulation backend reports access log overflow", "[simulation-backend]")
{
    details::SimulationBackend::resetAll();
    RegisterA reg;
    for (std::size_t index = 0; index <= details::SimulationBackend::accessLogCapacity; ++index) {
        reg.writeRaw(static_cast<std::uint32_t>(index));
    }

    REQUIRE(details::SimulationBackend::accesses().size() == details::SimulationBackend::accessLogCapacity);
    REQUIRE(details::SimulationBackend::hasAccessLogOverflowed());
}

TEST_CASE("Simulation backend write hooks model clear-on-write side effects", "[simulation-backend]")
{
    details::SimulationBackend::resetAll();
    RegisterA reg;
    reg.reset();
    reg.writeRaw(0x7U);
    details::SimulationBackend::setWriteHook<std::uint32_t>(DCMI::base_address, &clearWrittenBits);
    details::SimulationBackend::clearAccessLog();

    reg.writeRaw(0x2U);

    REQUIRE(reg.peek() == 0x5U);
    REQUIRE(expect_write(DCMI::base_address, 0x2U));
    REQUIRE(details::SimulationBackend::accesses().size() == 1U);
}

TEST_CASE("Bit-band field operations use the alias address", "[bit-band]")
{
    details::SimulationBackend::resetAll();
    BitBandRegister reg;
    reg.reset();

    reg.bitBandSet(BitBandTestField{});
    REQUIRE(reg.bitBandRead(BitBandTestField{}) == 1U);
    reg.bitBandClear(BitBandTestField{});
    REQUIRE(reg.peek() == 0U);

    const auto accesses = details::SimulationBackend::accesses();
    REQUIRE(accesses.size() == 3U);
    REQUIRE(accesses[0].address == 0x42000008U);
    REQUIRE(accesses[0].kind == details::SimulatedAccessKind::Write);
    REQUIRE(accesses[1].address == 0x42000008U);
    REQUIRE(accesses[1].kind == details::SimulatedAccessKind::Read);
    REQUIRE(accesses[2].value == 0U);
}

TEST_CASE("Generated field operations use SET CLR TOG aliases", "[atomic-alias]")
{
    AliasRecordingBackend::lastAddress = 0U;
    AliasRegister reg;

    reg.set(BitBandTestField{});
    REQUIRE(AliasRecordingBackend::lastAddress == 0x5004U);
    REQUIRE(AliasRecordingBackend::lastValue == BitBandTestField::mask);

    reg.clear(BitBandTestField{});
    REQUIRE(AliasRecordingBackend::lastAddress == 0x5008U);
    REQUIRE(AliasRecordingBackend::lastValue == BitBandTestField::mask);

    reg.toggle(BitBandTestField{});
    REQUIRE(AliasRecordingBackend::lastAddress == 0x500cU);
    REQUIRE(AliasRecordingBackend::lastValue == BitBandTestField::mask);
}

TEST_CASE("Simulation aliases update shared storage with one write", "[atomic-alias]")
{
    details::SimulationBackend::resetAll();
    SimulatedAliasRegister reg;
    reg.reset();

    reg.set(BitBandTestField{});
    REQUIRE(details::SimulationBackend::accesses().size() == 1U);
    REQUIRE(details::SimulationBackend::accesses()[0].address == 0x6004U);
    REQUIRE(reg.peek() == BitBandTestField::mask);

    details::SimulationBackend::clearAccessLog();
    reg.clear(BitBandTestField{});
    REQUIRE(details::SimulationBackend::accesses().size() == 1U);
    REQUIRE(details::SimulationBackend::accesses()[0].address == 0x6008U);
    REQUIRE(reg.peek() == 0U);

    details::SimulationBackend::clearAccessLog();
    reg.toggle(BitBandTestField{});
    REQUIRE(details::SimulationBackend::accesses().size() == 1U);
    REQUIRE(details::SimulationBackend::accesses()[0].address == 0x600cU);
    REQUIRE(reg.peek() == BitBandTestField::mask);
}
