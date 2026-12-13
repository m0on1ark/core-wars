#include "core.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

TEST(CoreTest, ConstructorRejectsNonPositiveSize) {
  EXPECT_THROW(Core(0), std::invalid_argument);
  EXPECT_THROW(Core(-5), std::invalid_argument);
}

TEST(CoreTest, Initialization) {
  auto const size = 100;
  Core core(size);

  EXPECT_EQ(core.size(), size);

  auto instr = core.read(50);
  EXPECT_EQ(instr.opcode, Opcode::DAT);
}

TEST(CoreTest, ReadWrite) {
  Core core(8000);
  Instruction test_instr{Opcode::MOV,
                         Modifier::AB,
                         {AddressingMode::Immediate, 4},
                         {AddressingMode::Direct, 2}};

  core.write(10, test_instr);
  auto read_instr = core.read(10);

  EXPECT_EQ(read_instr.opcode, Opcode::MOV);
  EXPECT_EQ(read_instr.modifier, Modifier::AB);
  EXPECT_EQ(read_instr.a.value, 4);
}

TEST(CoreTest, CircularAddressing) {
  auto const size = 100;
  Core core(size);

  Instruction test_instr{Opcode::ADD,
                         std::nullopt,
                         {AddressingMode::Direct, 1},
                         {AddressingMode::Direct, 1}};

  core.write(10, test_instr);

  EXPECT_EQ(core.read(110).opcode, Opcode::ADD);
  EXPECT_EQ(core.read(-90).opcode, Opcode::ADD);
  EXPECT_EQ(core.read(-190).opcode, Opcode::ADD);

  core.write(99, test_instr);
  EXPECT_EQ(core.read(-1).opcode, Opcode::ADD);
}

TEST(CoreTest, BoundaryConditions) {
  auto const size = 8000;
  Core core(size);
  Instruction test_instr{Opcode::SUB,
                         std::nullopt,
                         {AddressingMode::Immediate, 1},
                         {AddressingMode::Direct, 1}};

  core.write(0, test_instr);
  core.write(size - 1, test_instr);

  EXPECT_EQ(core.read(0).opcode, Opcode::SUB);
  EXPECT_EQ(core.read(size - 1).opcode, Opcode::SUB);

  EXPECT_EQ(core.read(size).opcode, Opcode::SUB);
  EXPECT_EQ(core.read(-1).opcode, Opcode::SUB);
}

TEST(CoreTest, ExtremeWrapAround) {
  auto const size = 10;
  Core core(size);
  Instruction test_instr{Opcode::JMP,
                         std::nullopt,
                         {AddressingMode::Direct, 0},
                         {AddressingMode::Direct, 0}};

  core.write(5, test_instr);

  EXPECT_EQ(core.read(10000005).opcode, Opcode::JMP);

  EXPECT_EQ(core.read(-9999995).opcode, Opcode::JMP);
}