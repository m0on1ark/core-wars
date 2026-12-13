#include "parser.hpp"
#include "instruction.hpp"
#include <charconv>
#include <cstddef>
#include <optional>
#include <string_view>

auto Parser::trim(std::string_view str) noexcept -> std::string_view {
  auto const first = str.find_first_not_of(" \t\r\n");
  if (first == std::string_view::npos) {
    return {};
  }
  auto const last = str.find_last_not_of(" \t\r\n");
  return str.substr(first, last - first + 1);
}

auto Parser::parse_line(std::string_view line) -> std::optional<Instruction> {
  auto const comment_pos = line.find(';');
  auto const cleaned = trim(line.substr(0, comment_pos));

  if (cleaned.empty())
    return std::nullopt;

  auto const space_pos = cleaned.find_first_of(" \t");
  if (space_pos == std::string_view::npos)
    throw ParserException("Missing operands space");

  auto const inst_part = trim(cleaned.substr(0, space_pos));
  auto const operands_part = trim(cleaned.substr(space_pos));

  auto const dot_pos = inst_part.find('.');
  auto const opcode_str = inst_part.substr(0, dot_pos);

  std::optional<Modifier> modifier;
  if (dot_pos != std::string_view::npos)
    modifier = parse_modifier(inst_part.substr(dot_pos + 1));

  auto const comma_pos = operands_part.find(',');

  std::string_view op_a_str;
  std::string_view op_b_str;

  if (comma_pos == std::string_view::npos) {
    op_a_str = trim(operands_part);
    op_b_str = "0";
  } else {
    op_a_str = trim(operands_part.substr(0, comma_pos));
    op_b_str = trim(operands_part.substr(comma_pos + 1));
  }

  return Instruction{
      parse_opcode(opcode_str),
      modifier,
      parse_operand(op_a_str),
      parse_operand(op_b_str),

  };
}

auto Parser::parse_opcode(std::string_view token) -> Opcode {
  if (token == "DAT")
    return Opcode::DAT;
  if (token == "MOV")
    return Opcode::MOV;
  if (token == "ADD")
    return Opcode::ADD;
  if (token == "SUB")
    return Opcode::SUB;
  if (token == "JMP")
    return Opcode::JMP;
  if (token == "JMZ")
    return Opcode::JMZ;
  if (token == "JMN")
    return Opcode::JMN;
  if (token == "DJN")
    return Opcode::DJN;
  if (token == "CMP")
    return Opcode::CMP;
  if (token == "SLT")
    return Opcode::SLT;
  if (token == "SPL")
    return Opcode::SPL;

  throw ParserException(std::format("Unknown opcode: {}", token));
}

auto Parser::parse_modifier(std::string_view token) -> Modifier {
  if (token == "A")
    return Modifier::A;
  if (token == "B")
    return Modifier::B;
  if (token == "AB")
    return Modifier::AB;
  if (token == "BA")
    return Modifier::BA;
  if (token == "F")
    return Modifier::F;
  if (token == "X")
    return Modifier::X;
  if (token == "I")
    return Modifier::I;

  throw ParserException(std::format("Unknown modifier: {}", token));
}

auto Parser::parse_operand(std::string_view token) -> Operand {
  if (token.empty()) {
    throw ParserException("Empty operand token");
  }

  auto mode = AddressingMode::Direct;
  auto value_str = token;

  char const first = token.front();
  if (first == '#') {
    mode = AddressingMode::Immediate;
    value_str.remove_prefix(1);
  } else if (first == '$') {
    mode = AddressingMode::Direct;
    value_str.remove_prefix(1);
  } else if (first == '@') {
    mode = AddressingMode::IndirectA;
    value_str.remove_prefix(1);
  } else if (first == '{') {
    mode = AddressingMode::PredecrementA;
    value_str.remove_prefix(1);
  } else if (first == '<') {
    mode = AddressingMode::PredecrementB;
    value_str.remove_prefix(1);
  } else if (first == '*') {
    mode = AddressingMode::IndirectB;
    value_str.remove_prefix(1);
  } else if (first == '}') {
    mode = AddressingMode::PostincrementA;
    value_str.remove_prefix(1);
  } else if (first == '>') {
    mode = AddressingMode::PostincrementB;
    value_str.remove_prefix(1);
  }

  if (value_str.empty()) {
    throw ParserException(
        std::format("Missing value after modifier in operand: {}", token));
  }

  std::int32_t value{};
  auto const [ptr, ec] = std::from_chars(
      value_str.data(), value_str.data() + value_str.size(), value);

  if (ec != std::errc{}) {
    throw ParserException(std::format("Invalid numeric value: {}", value_str));
  }

  if (ptr != value_str.data() + value_str.size()) {
    throw ParserException(
        std::format("Trailing garbage in operand: {}", value_str));
  }

  return Operand{mode, value};
}

auto Parser::parse_warrior(std::string_view code) -> std::vector<Instruction> {
  std::vector<Instruction> instructions;

  std::size_t start = 0;
  while (start < code.size()) {
    auto end = code.find('\n', start);
    if (end == std::string_view::npos) {
      end = code.size();
    }

    auto const line = code.substr(start, end - start);

    auto const instr_opt = parse_line(line);
    if (instr_opt.has_value()) {
      instructions.push_back(instr_opt.value());
    }

    start = end + 1;
  }

  if (instructions.empty()) {
    throw ParserException("Warrior program contains no instructions");
  }
  return instructions;
}
