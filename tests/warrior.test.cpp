#include "warrior.hpp"
#include <gtest/gtest.h>

TEST(WarriorTest, Initialization) {
  std::vector<Instruction> const code = {
      Instruction{Opcode::MOV,
                  std::nullopt,
                  {AddressingMode::Direct, 0},
                  {AddressingMode::Direct, 1}},
      Instruction{Opcode::DAT,
                  std::nullopt,
                  {AddressingMode::Direct, 0},
                  {AddressingMode::Direct, 0}}};

  Warrior warrior(42, code);

  EXPECT_EQ(warrior.get_id(), 42);
  EXPECT_EQ(warrior.get_code().size(), 2);
  EXPECT_EQ(warrior.get_code()[0].opcode, Opcode::MOV);

  EXPECT_FALSE(warrior.is_alive());
}

TEST(WarriorTest, SingleThreadExecution) {
  Warrior warrior(1, {});

  warrior.add_thread(100);
  EXPECT_TRUE(warrior.is_alive());
  EXPECT_EQ(warrior.get_next_instruction_pointer(), 100);

  warrior.advance_current_thread(101);
  EXPECT_TRUE(warrior.is_alive());
  EXPECT_EQ(warrior.get_next_instruction_pointer(), 101);

  warrior.kill_current_thread();
  EXPECT_FALSE(warrior.is_alive());
}

TEST(WarriorTest, MultiThreadingRoundRobin) {
  Warrior warrior(2, {});

  warrior.add_thread(10);
  warrior.add_thread(20);

  EXPECT_TRUE(warrior.is_alive());

  EXPECT_EQ(warrior.get_next_instruction_pointer(), 10);
  warrior.advance_current_thread(11);

  EXPECT_EQ(warrior.get_next_instruction_pointer(), 20);
  warrior.advance_current_thread(21);

  EXPECT_EQ(warrior.get_next_instruction_pointer(), 11);
  warrior.kill_current_thread();

  EXPECT_EQ(warrior.get_next_instruction_pointer(), 21);
  warrior.kill_current_thread();

  EXPECT_FALSE(warrior.is_alive());
}

TEST(WarriorTest, EmptyQueueSafety) {
  Warrior warrior(3, {});

  EXPECT_FALSE(warrior.is_alive());

  warrior.advance_current_thread(42);
  EXPECT_FALSE(warrior.is_alive());

  warrior.kill_current_thread();
  EXPECT_FALSE(warrior.is_alive());
}

TEST(WarriorTest, MultipleThreadsDeath) {
  Warrior warrior(4, {});

  warrior.add_thread(1);
  warrior.add_thread(2);
  warrior.add_thread(3);

  EXPECT_TRUE(warrior.is_alive());
  EXPECT_EQ(warrior.get_next_instruction_pointer(), 1);

  warrior.kill_current_thread();
  EXPECT_TRUE(warrior.is_alive());
  EXPECT_EQ(warrior.get_next_instruction_pointer(), 2);

  warrior.advance_current_thread(22);
  EXPECT_TRUE(warrior.is_alive());
  EXPECT_EQ(warrior.get_next_instruction_pointer(), 3);

  warrior.kill_current_thread();
  EXPECT_TRUE(warrior.is_alive());
  EXPECT_EQ(warrior.get_next_instruction_pointer(), 22);

  warrior.kill_current_thread();
  EXPECT_FALSE(warrior.is_alive());
}

TEST(WarriorTest, LargeThreadCountRoundRobin) {
  Warrior warrior(5, {});

  for (std::int32_t i = 0; i < 100; ++i) {
    warrior.add_thread(i);
  }

  EXPECT_TRUE(warrior.is_alive());

  for (std::int32_t i = 0; i < 100; ++i) {
    EXPECT_EQ(warrior.get_next_instruction_pointer(), i);
    warrior.advance_current_thread(i + 100);
  }

  for (std::int32_t i = 0; i < 100; ++i) {
    EXPECT_EQ(warrior.get_next_instruction_pointer(), i + 100);
    warrior.kill_current_thread();
  }

  EXPECT_FALSE(warrior.is_alive());
}