#pragma once
#include "instruction.hpp"
#include <cstdint>
#include <vector>

class Core {
public:
  explicit Core(std::int32_t size = 8000);

  [[nodiscard]] auto read(std::int32_t address) const -> Instruction {
    return memory_[normalize(address)];
  }

  auto write(std::int32_t address, const Instruction &instruction) -> void {
    memory_[normalize(address)] = instruction;
  }

  [[nodiscard]] auto size() const noexcept -> std::int32_t {
    return static_cast<std::int32_t>(memory_.size());
  }

  [[nodiscard]] auto normalize(std::int32_t address) const noexcept
      -> std::int32_t {
    auto const core_size = size();
    auto result = address % core_size;
    if (result < 0)
      result += core_size;
    return result;
  }

private:
  std::vector<Instruction> memory_;
};