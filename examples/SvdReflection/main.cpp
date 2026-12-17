#include "reflection_examples/svd_parser.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <meta>
#include <string_view>
#include <vector>

namespace {
using reflection_examples::svd::access_mode;

constexpr char embedded_svd[] = {
#embed "device.svd"
    ,
    '\0'
};
constexpr std::string_view svd_text{ embedded_svd, sizeof(embedded_svd) - 1 };
constexpr auto parsed_svd = reflection_examples::svd::parse(svd_text);

constexpr bool cpu_optional_properties_default()
{
    reflection_examples::svd::cpu_description cpu{};
    reflection_examples::svd::parse_error error{};
    return reflection_examples::svd::detail::parse_cpu("<cpu></cpu>", cpu, error) && !cpu.mpu_present && !cpu.fpu_present && cpu.nvic_priority_bits == 0
           && !cpu.vendor_systick_config;
}

static_assert(cpu_optional_properties_default());
static_assert(parsed_svd, "the embedded SVD must be valid");
static_assert(parsed_svd.device.vendor == "Example Semiconductor");
static_assert(parsed_svd.device.vendor_id == "EXM");
static_assert(parsed_svd.device.series == "Example32");
static_assert(parsed_svd.device.cpu.name == "CM33");
static_assert(parsed_svd.device.cpu.byte_order == reflection_examples::svd::endian::little);
static_assert(parsed_svd.device.cpu.mpu_present && parsed_svd.device.cpu.fpu_present);
static_assert(parsed_svd.device.cpu.nvic_priority_bits == 4);
static_assert(parsed_svd.device.address_unit_bits == 8);
static_assert(parsed_svd.device.defaults.reset_mask.value() == 0xFFFFFFFF);
static_assert(parsed_svd.peripheral.base_address == 0x40000000);
static_assert(parsed_svd.peripheral.group_name == "TIMER");
static_assert(parsed_svd.peripheral.header_struct_name == "Timer0Registers");
static_assert(parsed_svd.peripheral.derived_from == "TIMER_TEMPLATE");
static_assert(parsed_svd.peripheral.address_block_count == 2);
static_assert(parsed_svd.peripheral.address_blocks[1].usage == reflection_examples::svd::address_block_usage::reserved);
static_assert(parsed_svd.peripheral.interrupt_count == 1);
static_assert(parsed_svd.peripheral.interrupts[0].value == 24);
static_assert(parsed_svd.peripheral.register_count == 6);
static_assert(parsed_svd.peripheral.registers[0].field_count == 3);
static_assert(parsed_svd.peripheral.registers[0].display_name == "Timer Control");
static_assert(parsed_svd.peripheral.registers[0].data_type == "uint32_t");
static_assert(parsed_svd.peripheral.registers[0].reset_mask.value() == 0xF);
static_assert(parsed_svd.peripheral.registers[0].write_constraint.kind == reflection_examples::svd::write_constraint_kind::use_enumerated_values);
static_assert(parsed_svd.peripheral.registers[0].fields[1].name == "MODE");
static_assert(parsed_svd.peripheral.registers[0].fields[1].derived_from == "CONTROL.MODE_TEMPLATE");
static_assert(parsed_svd.peripheral.registers[0].fields[1].enumerated_value_count == 4);
static_assert(parsed_svd.peripheral.registers[0].fields[1].enumerated_values[2].name == "Pwm");
static_assert(parsed_svd.peripheral.registers[0].fields[1].enumerated_values[2].value == 2);
static_assert(parsed_svd.peripheral.registers[0].fields[1].enumerated_values[2].usage == reflection_examples::svd::enum_usage::write);
static_assert(parsed_svd.peripheral.registers[0].fields[1].enumerated_values[3].is_default);
static_assert(parsed_svd.peripheral.registers[1].fields[0].bit_offset == 0);
static_assert(parsed_svd.peripheral.registers[1].fields[0].bit_width == 1);
static_assert(parsed_svd.peripheral.registers[1].fields[0].read_side_effect == reflection_examples::svd::read_action::clear);
static_assert(parsed_svd.peripheral.registers[2].dimension.count.value() == 4);
static_assert(parsed_svd.peripheral.registers[2].dimension.increment.value() == 2);
static_assert(parsed_svd.peripheral.registers[2].dimension.array_index_name == "PrescalerIndex");
static_assert(parsed_svd.peripheral.registers[2].dimension.array_index_count == 4);
static_assert(parsed_svd.peripheral.registers[2].dimension.array_indices[3].name == "Channel3");
static_assert(parsed_svd.peripheral.registers[2].dimension.array_indices[3].value == 3);
static_assert(parsed_svd.peripheral.registers[2].fields[0].write_constraint.maximum.value() == 255);
static_assert(parsed_svd.peripheral.registers[3].fields[0].bit_width == 64);
static_assert(parsed_svd.peripheral.registers[4].derived_from == "COUNT");
static_assert(parsed_svd.peripheral.cluster_count == 3);
static_assert(parsed_svd.peripheral.clusters[0].dimension.count.value() == 2);
static_assert(parsed_svd.peripheral.clusters[0].register_count == 2);
static_assert(parsed_svd.peripheral.clusters[0].registers[1].alternate_register == "VALUE");
static_assert(parsed_svd.peripheral.clusters[1].parent_name == "CHANNEL");
static_assert(parsed_svd.peripheral.clusters[1].registers[0].modified_write == reflection_examples::svd::modified_write_values::one_to_toggle);
static_assert(parsed_svd.peripheral.clusters[2].derived_from == "CHANNEL");

template<typename Value, access_mode Access>
class register_value
{
  public:
    using value_type = Value;

  [[nodiscard]] Value read() const volatile requires(Access != access_mode::write_only) { return value_; }

  void write(Value value) volatile requires(Access != access_mode::read_only) { value_ = value; }

  private : volatile Value value_ {};
};

template<std::size_t Size>
struct reserved_bytes
{
    std::array<std::byte, Size> data;
};

struct TimerRegisters;


consteval std::meta::info value_type(std::uint32_t width)
{
    switch (width) {
    case 8:
        return ^^typename std::uint8_t;
    case 16:
        return ^^typename std::uint16_t;
    case 32:
        return ^^typename std::uint32_t;
    case 64:
        return ^^typename std::uint64_t;
    default:
        throw "unsupported SVD register width";
    }
}

consteval std::meta::info register_type(const auto &description)
{
    return std::meta::substitute(^^register_value,
      {
        value_type(description.width_bits), std::meta::reflect_constant(description.access) });
}

constexpr std::array reserved_names{ "_reserved_0",
    "_reserved_1",
    "_reserved_2",
    "_reserved_3",
    "_reserved_4",
    "_reserved_5",
    "_reserved_6",
    "_reserved_7",
    "_reserved_8",
    "_reserved_9",
    "_reserved_10",
    "_reserved_11",
    "_reserved_12",
    "_reserved_13",
    "_reserved_14",
    "_reserved_15",
    "_reserved_16",
    "_reserved_17",
    "_reserved_18",
    "_reserved_19",
    "_reserved_20",
    "_reserved_21",
    "_reserved_22",
    "_reserved_23",
    "_reserved_24",
    "_reserved_25",
    "_reserved_26",
    "_reserved_27",
    "_reserved_28",
    "_reserved_29",
    "_reserved_30",
    "_reserved_31" };

consteval
{
    std::vector<std::meta::info> members;
    std::uint64_t current_offset{};
    std::size_t reserved_count{};

    for (std::size_t index = 0; index < parsed_svd.peripheral.register_count; ++index) {
        const auto &reg = parsed_svd.peripheral.registers[index];
        if (reg.address_offset < current_offset) {
            throw "SVD registers overlap";
        }
        if (reg.address_offset != current_offset) {
            if (reserved_count == reserved_names.size()) {
                throw "too many reserved SVD regions";
            }
            const auto gap = reg.address_offset - current_offset;
            const auto padding_type = std::meta::substitute(^^reserved_bytes,
              {
                std::meta::reflect_constant(static_cast<std::size_t>(gap)) });
            members.push_back(std::meta::data_member_spec(padding_type, { .name = reserved_names[reserved_count++] }));
        }
        members.push_back(std::meta::data_member_spec(register_type(reg), { .name = reg.name }));
        current_offset = reg.address_offset + reg.width_bits / 8;
    }
    std::meta::define_aggregate(^^TimerRegisters, members);
}

consteval bool generated_layout_matches_svd()
{
    constexpr auto context = std::meta::access_context::unchecked();
    constexpr static auto members = std::define_static_array(std::meta::nonstatic_data_members_of(^^TimerRegisters, context));

    for (std::size_t index = 0; index < parsed_svd.peripheral.register_count; ++index) {
        const auto &expected = parsed_svd.peripheral.registers[index];
        bool layout_valid{};
        template for (constexpr auto member : members)
        {
            if (std::meta::identifier_of(member) == expected.name) {
                layout_valid =
                  (std::meta::offset_of(member).bytes == static_cast<std::ptrdiff_t>(expected.address_offset)) && (std::meta::size_of(member) == expected.width_bits / 8);
            }
        }
        if (!layout_valid) {
            return false;
        }
    }
    return true;
}

static_assert(generated_layout_matches_svd(), "generated register layout must match the SVD");

template<typename Register>
concept writable_register = requires(Register &reg) { reg.write(typename Register::value_type{}); };

template<typename Register>
concept readable_register = requires(const Register &reg) { reg.read(); };

static_assert(writable_register<decltype(TimerRegisters::CONTROL)>);
static_assert(!writable_register<decltype(TimerRegisters::STATUS)>);
static_assert(readable_register<decltype(TimerRegisters::STATUS)>);
}// namespace

int main()
{
    TimerRegisters timer{};
    timer.CONTROL.write(0x1u);
    timer.PRESCALER.write(8u);
    timer.COUNT.write(42u);
    timer.COMPARE.write(100u);

    std::printf("Timer size: %zu\n", sizeof(timer));

    std::printf("%.*s register map: %zu bytes at 0x%llx\n",
      static_cast<int>(parsed_svd.peripheral.name.size()),
      parsed_svd.peripheral.name.data(),
      sizeof(TimerRegisters),
      static_cast<unsigned long long>(parsed_svd.peripheral.base_address));
    return timer.CONTROL.read() == 1u && timer.STATUS.read() == 0u && timer.PRESCALER.read() == 8u && timer.COUNT.read() == 42u && timer.COMPARE.read() == 100u
               && timer.IRQ_STATUS.read() == 0u
             ? 0
             : 1;
}
