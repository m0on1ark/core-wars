#include "visualizer.hpp"
#include "instruction.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <iterator>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

constexpr std::string_view kClearScreen = "\033[2J\033[H";
constexpr std::string_view kResetColor = "\033[0m";
constexpr std::string_view kProgramCounterStyle = "\033[1;7m";
constexpr std::array<std::string_view, 6> kWarriorColors = {
    "\033[31m", "\033[34m", "\033[32m", "\033[33m", "\033[35m", "\033[36m",
};

[[nodiscard]] auto warrior_color(std::size_t warrior_index)
    -> std::string_view {
  return kWarriorColors[warrior_index % kWarriorColors.size()];
}

[[nodiscard]] auto map_opcode_to_symbol(Opcode opcode, std::int32_t owner)
    -> char {
  switch (opcode) {
  case Opcode::DAT:
    return (owner >= 0) ? 'D' : '.';
  case Opcode::MOV:
    return 'M';
  case Opcode::ADD:
    return 'A';
  case Opcode::SUB:
    return 'S';
  case Opcode::JMP:
    return 'J';
  case Opcode::JMZ:
    return 'Z';
  case Opcode::JMN:
    return 'N';
  case Opcode::DJN:
    return 'd';
  case Opcode::CMP:
    return 'C';
  case Opcode::SLT:
    return 'L';
  case Opcode::SPL:
    return 'P';
  }
  return '?';
}

} // namespace

void ConsoleVisualizer::render(const Game &game_state) {
  std::string frame{kClearScreen};
  auto frame_writer = std::back_inserter(frame);

  std::format_to(frame_writer, "=== CORE WARS ===\nCycle: {} / {}  ",
                 game_state.get_current_cycle(), game_state.get_max_cycles());

  const std::size_t warrior_count = game_state.get_warriors_count();
  for (std::size_t warrior_index = 0; warrior_index < warrior_count;
       ++warrior_index) {
    const auto &current_warrior = game_state.get_warrior(warrior_index);
    std::format_to(frame_writer, "{}[W{} {}]{} ", warrior_color(warrior_index),
                   current_warrior.get_id(),
                   current_warrior.is_alive() ? "alive" : "DEAD", kResetColor);
  }
  std::format_to(frame_writer, "\n-----------------\n\n");

  std::vector<std::pair<std::size_t, std::int32_t>> active_program_counters;
  for (std::size_t warrior_index = 0; warrior_index < warrior_count;
       ++warrior_index) {
    const auto &current_warrior = game_state.get_warrior(warrior_index);
    if (current_warrior.is_alive())
      active_program_counters.emplace_back(
          warrior_index, current_warrior.get_next_instruction_pointer());
  }

  const auto &core_ref = game_state.get_core();
  const std::size_t core_size = static_cast<std::size_t>(core_ref.size());
  for (std::size_t cell_index = 0; cell_index < core_size; ++cell_index) {
    const std::int32_t address = static_cast<std::int32_t>(cell_index);
    const Instruction cell_instruction = core_ref.read(address);
    const std::int32_t owner = game_state.get_cell_owner(address);
    const char symbol = map_opcode_to_symbol(cell_instruction.opcode, owner);

    std::optional<std::size_t> pc_owner_index;
    for (const auto &[bound_warrior_index, bound_pc] :
         active_program_counters) {
      if (bound_pc == address) {
        pc_owner_index = bound_warrior_index;
        break;
      }
    }

    std::optional<std::size_t> cell_owner_index;
    if (owner >= 0 && symbol != '.') {
      for (std::size_t search_index = 0; search_index < warrior_count;
           ++search_index) {
        if (game_state.get_warrior(search_index).get_id() == owner) {
          cell_owner_index = search_index;
          break;
        }
      }
    }

    if (pc_owner_index.has_value()) {
      std::format_to(frame_writer, "{}{}{}{}",
                     warrior_color(pc_owner_index.value()),
                     kProgramCounterStyle, symbol, kResetColor);
    } else if (cell_owner_index.has_value()) {
      std::format_to(frame_writer, "{}{}{}",
                     warrior_color(cell_owner_index.value()), symbol,
                     kResetColor);
    } else {
      frame.push_back(symbol);
    }

    frame.push_back(' ');
    if ((cell_index + 1) % columns_per_row == 0)
      frame.push_back('\n');
  }

  std::format_to(frame_writer, "\n-----------------\n");
  if (game_state.is_game_over()) {
    std::format_to(frame_writer, "  GAME OVER!\n");
    if (const auto winner = game_state.get_winner_id())
      std::format_to(frame_writer, "  Winner: Warrior {}\n", winner.value());
    else
      std::format_to(frame_writer, "  Draw!\n");
    std::format_to(frame_writer, "-----------------\n");
  }

  std::print("{}", frame);
}
