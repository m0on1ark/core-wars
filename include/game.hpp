#pragma once
#include "core.hpp"
#include "instruction.hpp"
#include "warrior.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>

class Game {
public:
  virtual ~Game() = default;
  [[nodiscard]] virtual auto get_core() const noexcept -> const Core & = 0;
  [[nodiscard]] virtual auto get_current_cycle() const noexcept
      -> std::uint32_t = 0;
  [[nodiscard]] virtual auto get_max_cycles() const noexcept
      -> std::uint32_t = 0;
  [[nodiscard]] virtual auto get_warriors_count() const noexcept
      -> std::size_t = 0;
  [[nodiscard]] virtual auto get_warrior(std::size_t index) const
      -> const Warrior & = 0;
  [[nodiscard]] virtual auto get_cell_owner(std::int32_t address) const noexcept
      -> std::int32_t = 0;
  [[nodiscard]] virtual auto is_game_over() const noexcept -> bool = 0;
  [[nodiscard]] virtual auto get_winner_id() const noexcept
      -> std::optional<std::int32_t> = 0;
};
