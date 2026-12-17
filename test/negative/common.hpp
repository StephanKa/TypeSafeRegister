#pragma once

#include <EnumeratedField.h>
#include <Register.h>

struct NegativeTestTag
{
};

using ReadOnlyField = BitField<NegativeTestTag, 0, 1, "READ_ONLY", READONLY>;
using WriteOnlyField = BitField<NegativeTestTag, 0, 1, "WRITE_ONLY", WRITEONLY>;
using FirstField = BitField<NegativeTestTag, 0, 1, "FIRST">;
using SecondField = BitField<NegativeTestTag, 1, 1, "SECOND">;
using RangeField = BitField<NegativeTestTag,
  0,
  3,
  "RANGE",
  READWRITE,
  std::uint32_t,
  details::ModifiedWriteValue::None,
  details::ReadAction::None,
  details::WriteConstraint{ details::WriteConstraintKind::Range, 1, 4 }>;

enum class ExpectedMode : std::uint32_t
{
    Enabled = 1,
};

enum class WrongMode : std::uint32_t
{
    Enabled = 1,
};

using EnumField = EnumeratedField<ExpectedMode,
  0,
  2,
  "ENUM",
  READWRITE,
  std::uint32_t,
  details::ModifiedWriteValue::None,
  details::ReadAction::None,
  details::WriteConstraint{ details::WriteConstraintKind::Enumerated, 0, 0 },
  details::EnumValues<ExpectedMode, ExpectedMode::Enabled>>;

using ReadOnlyRegister = Register<std::uint32_t, 0x100U, 0U, READONLY, "READ_ONLY", ReadOnlyField>;
using WriteOnlyRegister = Register<std::uint32_t, 0x104U, 0U, WRITEONLY, "WRITE_ONLY", WriteOnlyField>;
using FirstRegister = Register<std::uint32_t, 0x108U, 0U, READWRITE, "FIRST", FirstField>;
using SecondRegister = Register<std::uint32_t, 0x10cU, 0U, READWRITE, "SECOND", SecondField>;
using RangeRegister = Register<std::uint32_t, 0x110U, 0U, READWRITE, "RANGE", RangeField>;
using EnumRegister = Register<std::uint32_t, 0x114U, 0U, READWRITE, "ENUM", EnumField>;
