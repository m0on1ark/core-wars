#pragma once
#include "core.hpp"
#include "game.hpp"
#include "instruction.hpp"
#include "warrior.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <queue>
#include <vector>

class VirtualMachine : public Game {
public:
  static constexpr std::size_t kMaxThreadsPerWarrior = 64;

  explicit VirtualMachine(Core core_board, std::uint32_t max_cycles = 80000);

  void load_warrior(Warrior warrior, std::int32_t load_address);
  void step();
  void run();

  [[nodiscard]] auto is_game_over() const noexcept -> bool override;
  [[nodiscard]] auto get_winner_id() const noexcept
      -> std::optional<std::int32_t> override;

  [[nodiscard]] auto get_core() const noexcept -> const Core & override {
    return core;
  }
  [[nodiscard]] auto get_current_cycle() const noexcept
      -> std::uint32_t override {
    return current_cycle;
  }
  [[nodiscard]] auto get_max_cycles() const noexcept -> std::uint32_t override {
    return max_cycles;
  }
  [[nodiscard]] auto get_warriors_count() const noexcept
      -> std::size_t override {
    return warriors.size();
  }
  [[nodiscard]] auto get_warrior(std::size_t index) const
      -> const Warrior & override {
    return warriors.at(index);
  }

  [[nodiscard]] auto get_cell_owner(std::int32_t address) const noexcept
      -> std::int32_t override {
    return cell_owner[static_cast<std::size_t>(core.normalize(address))];
  }

private:
  Core core;
  std::vector<Warrior> warriors;
  std::queue<std::size_t> turn_queue;
  std::uint32_t current_cycle{0};
  std::uint32_t max_cycles;
  std::vector<std::int32_t> cell_owner;

  struct ExecutionContext {
    std::int32_t program_counter;
    std::int32_t source_address;
    std::int32_t destination_address;
    std::int32_t owner_id;
    Modifier modifier;
    Instruction source_instruction;
  };

  [[nodiscard]] auto resolve_operand_address(std::int32_t program_counter,
                                             const Operand &operand,
                                             std::int32_t owner_id)
      -> std::int32_t;

  void write_with_ownership(std::int32_t address,
                            const Instruction &instruction,
                            std::int32_t owner_id);

  void execute_instruction(Warrior &warrior, std::int32_t program_counter,
                           const Instruction &current_instruction);

  void advance_thread(Warrior &warrior, std::int32_t program_counter,
                      std::int32_t offset);
  void execute_move(Warrior &warrior, const ExecutionContext &context);
  void execute_arithmetic(Warrior &warrior, const ExecutionContext &context,
                          Opcode opcode);
  void execute_conditional_jump(Warrior &warrior,
                                const ExecutionContext &context,
                                const Instruction &current_instruction);
  void execute_decrement_jump(Warrior &warrior,
                              const ExecutionContext &context);
  void execute_comparison(Warrior &warrior, const ExecutionContext &context,
                          Opcode opcode);

  [[nodiscard]] static auto resolve_modifier(
      Opcode opcode, AddressingMode a_mode, AddressingMode b_mode,
      std::optional<Modifier> explicit_modifier) -> Modifier;
};
