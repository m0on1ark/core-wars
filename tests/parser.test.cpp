#include "parser.hpp"
#include <gtest/gtest.h>

TEST(ParserTest, ParseBasicInstruction) {
  auto const instr_opt = Parser::parse_line("ADD.AB #4, $2");
  ASSERT_TRUE(instr_opt.has_value());
  auto const instr = instr_opt.value();

  EXPECT_EQ(instr.opcode, Opcode::ADD);

  ASSERT_TRUE(instr.modifier.has_value());
  EXPECT_EQ(instr.modifier.value(), Modifier::AB);

  EXPECT_EQ(instr.a.mode, AddressingMode::Immediate);
  EXPECT_EQ(instr.a.value, 4);

  EXPECT_EQ(instr.b.mode, AddressingMode::Direct);
  EXPECT_EQ(instr.b.value, 2);
}

TEST(ParserTest, ParseDefaultsAndSpacing) {
  auto const instr_opt = Parser::parse_line("  MOV   -1 , @5  ");
  ASSERT_TRUE(instr_opt.has_value());
  auto const instr = instr_opt.value();

  EXPECT_EQ(instr.opcode, Opcode::MOV);
  EXPECT_FALSE(instr.modifier.has_value());

  EXPECT_EQ(instr.a.mode, AddressingMode::Direct);
  EXPECT_EQ(instr.a.value, -1);

  EXPECT_EQ(instr.b.mode, AddressingMode::IndirectA);
  EXPECT_EQ(instr.b.value, 5);
}

TEST(ParserTest, ParseWithComments) {
  auto const instr_opt = Parser::parse_line("JMP 0, 0 ; this is a jump \t\r\n");
  ASSERT_TRUE(instr_opt.has_value());
  auto const instr = instr_opt.value();

  EXPECT_EQ(instr.opcode, Opcode::JMP);
  EXPECT_EQ(instr.a.value, 0);
  EXPECT_EQ(instr.b.value, 0);
}

TEST(ParserTest, ParseAllAddressingModes) {
  auto const instr_opt = Parser::parse_line("SUB.F <-5, *10");
  ASSERT_TRUE(instr_opt.has_value());
  auto const instr = instr_opt.value();

  EXPECT_EQ(instr.opcode, Opcode::SUB);
  EXPECT_EQ(instr.modifier.value(), Modifier::F);
  EXPECT_EQ(instr.a.mode, AddressingMode::PredecrementB);
  EXPECT_EQ(instr.a.value, -5);
  EXPECT_EQ(instr.b.mode, AddressingMode::IndirectB);
  EXPECT_EQ(instr.b.value, 10);
}

TEST(ParserTest, ParseExceptions) {
  EXPECT_EQ(Parser::parse_line("   ; nothing here"), std::nullopt);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("XYZ 1, 2")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("ADD.XYZ 1, 2")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("ADD 1, $abc")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("ADD 1 2")),
               ParserException);
}

TEST(ParserTest, ParseNumericalLimitsAndZeros) {
  auto const instr1_opt = Parser::parse_line("MOV.I 2147483647, -2147483648");
  ASSERT_TRUE(instr1_opt.has_value());
  auto const instr1 = instr1_opt.value();
  EXPECT_EQ(instr1.a.value, 2147483647);
  EXPECT_EQ(instr1.b.value, -2147483648);

  auto const instr2_opt = Parser::parse_line("DAT 00042, -00007");
  ASSERT_TRUE(instr2_opt.has_value());
  auto const instr2 = instr2_opt.value();
  EXPECT_EQ(instr2.a.value, 42);
  EXPECT_EQ(instr2.b.value, -7);

  auto const instr3_opt = Parser::parse_line("JMP 0, 000000000000000000000");
  ASSERT_TRUE(instr3_opt.has_value());
  auto const instr3 = instr3_opt.value();
  EXPECT_EQ(instr3.a.value, 0);
  EXPECT_EQ(instr3.b.value, 0);
}

TEST(ParserTest, ParseSyntaxEdgeCases) {
  EXPECT_THROW(static_cast<void>(Parser::parse_line("ADD#1,2")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("MOV 1,")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("MOV ,2")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("MOV ,")), ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("MOV 1, 2, 3")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("ADD.A.B 1, 2")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("DAT 2147483648, 0")),
               ParserException);
  EXPECT_THROW(static_cast<void>(Parser::parse_line("DAT 0, -2147483649")),
               ParserException);
}

TEST(ParserTest, ParseValidCommentsEdgeCase) {
  auto const instr_opt = Parser::parse_line("MOV 1, 2 ;;;;; comment");
  ASSERT_TRUE(instr_opt.has_value());
  auto const instr = instr_opt.value();
  EXPECT_EQ(instr.opcode, Opcode::MOV);
  EXPECT_EQ(instr.a.value, 1);
  EXPECT_EQ(instr.b.value, 2);
}

TEST(ParserTest, ParseWarriorMultipleLines) {
  auto const code = "ADD #4, $2\n  MOV -1, @5 ; comment\n\nJMP 0, 0";
  auto const instrs = Parser::parse_warrior(code);
  ASSERT_EQ(instrs.size(), 3);
  EXPECT_EQ(instrs[0].opcode, Opcode::ADD);
  EXPECT_EQ(instrs[1].opcode, Opcode::MOV);
  EXPECT_EQ(instrs[2].opcode, Opcode::JMP);
}

TEST(ParserTest, ParseWarriorProgram) {
  std::string_view const code = "; My first bomber\n"
                                "ADD #4, $3  \n"
                                "MOV 2, @2\n"
                                "\n"
                                "JMP -2\n"
                                "DAT $0, $0 ; end of code";

  auto const instructions = Parser::parse_warrior(code);

  ASSERT_EQ(instructions.size(), 4);
  EXPECT_EQ(instructions[0].opcode, Opcode::ADD);
  EXPECT_EQ(instructions[1].opcode, Opcode::MOV);
  EXPECT_EQ(instructions[2].opcode, Opcode::JMP);
  EXPECT_EQ(instructions[3].opcode, Opcode::DAT);
}

TEST(ParserTest, ParseWarriorEmptyProgram) {
  EXPECT_THROW(
      static_cast<void>(Parser::parse_warrior(" ; only comments\n   \n")),
      ParserException);
}