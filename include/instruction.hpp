#pragma once
#include <cstdint>
#include <optional>

enum class Opcode { DAT, MOV, ADD, SUB, JMP, JMZ, JMN, DJN, CMP, SLT, SPL };
enum class Modifier { A, B, AB, BA, F, X, I };
enum class AddressingMode {
  Immediate,
  Direct,
  IndirectA,
  IndirectB,
  PredecrementA,
  PredecrementB,
  PostincrementA,
  PostincrementB
};

struct Operand {
  AddressingMode mode;
  std::int32_t value;

  [[nodiscard]] auto operator==(const Operand &) const -> bool = default;
};

struct Instruction {
  Opcode opcode;
  std::optional<Modifier> modifier;
  Operand a;
  Operand b;

  [[nodiscard]] auto operator==(const Instruction &) const -> bool = default;
};