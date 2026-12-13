#include "core.hpp"
#include <cstddef>
#include <stdexcept>

namespace {

[[nodiscard]] auto validated_size(std::int32_t size) -> std::size_t {
  if (size <= 0)
    throw std::invalid_argument("Core size must be positive");
  return static_cast<std::size_t>(size);
}

}

Core::Core(std::int32_t size)
    : memory_(validated_size(size),
              Instruction{Opcode::DAT, std::nullopt,
                          Operand{AddressingMode::Direct, 0},
                          Operand{AddressingMode::Direct, 0}}) {}
