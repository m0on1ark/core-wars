#pragma once

#include "game.hpp"
#include <chrono>
#include <cstddef>

class ConsoleVisualizer {
public:
  explicit ConsoleVisualizer(
      std::size_t columns = 64,
      std::chrono::milliseconds delay = std::chrono::milliseconds(20))
      : columns_per_row(columns), frame_delay(delay) {}

  void render(const Game &game_state);
  [[nodiscard]] auto get_frame_delay() const noexcept
      -> std::chrono::milliseconds {
    return frame_delay;
  }

private:
  std::size_t columns_per_row;
  std::chrono::milliseconds frame_delay;
};
