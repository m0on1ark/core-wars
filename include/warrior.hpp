#pragma once
#include "instruction.hpp"
#include <cstddef>
#include <cstdint>
#include <queue>
#include <utility>
#include <vector>

class Warrior {
public:
  explicit Warrior(std::int32_t id_, std::vector<Instruction> code_)
      : id{id_}, code{std::move(code_)} {}

  [[nodiscard]] auto get_id() const noexcept -> std::int32_t { return id; }

  [[nodiscard]] auto get_code() const noexcept
      -> const std::vector<Instruction> & {
    return code;
  }

  [[nodiscard]] auto is_alive() const noexcept -> bool {
    return !instruction_pointers.empty();
  }

  [[nodiscard]] auto get_thread_count() const noexcept -> std::size_t {
    return instruction_pointers.size();
  }

  [[nodiscard]] auto get_next_instruction_pointer() const -> std::int32_t {
    return instruction_pointers.front();
  }

  auto kill_current_thread() -> void {
    if (!instruction_pointers.empty()) {
      instruction_pointers.pop();
    }
  }

  auto advance_current_thread(std::int32_t next_address) -> void {
    if (!instruction_pointers.empty()) {
      instruction_pointers.pop();
      instruction_pointers.push(next_address);
    }
  }

  auto add_thread(std::int32_t address) -> void {
    instruction_pointers.push(address);
  }

private:
  std::int32_t id;
  std::vector<Instruction> code;
  std::queue<std::int32_t> instruction_pointers;
};