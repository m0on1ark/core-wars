#pragma once
#include "instruction.hpp"
#include <format>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

class ParserException : public std::runtime_error {
public:
  explicit ParserException(const std::string_view msg)
      : std::runtime_error(std::format("Parser Error: {}", msg)) {}
};

class Parser {
public:
  [[nodiscard]] static auto parse_line(std::string_view line)
      -> std::optional<Instruction>;

  [[nodiscard]] static auto parse_warrior(std::string_view code)
      -> std::vector<Instruction>;

private:
  [[nodiscard]] static auto parse_opcode(std::string_view token) -> Opcode;

  [[nodiscard]] static auto parse_modifier(std::string_view token) -> Modifier;

  [[nodiscard]] static auto parse_operand(std::string_view token) -> Operand;

  [[nodiscard]] static auto trim(std::string_view str) noexcept
      -> std::string_view;
};