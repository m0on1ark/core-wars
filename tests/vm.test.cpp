#include "vm.hpp"
#include "core.hpp"
#include "warrior.hpp"
#include "instruction.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <vector>

namespace {

auto make_dat() -> Instruction {
    return Instruction{Opcode::DAT, std::nullopt,
                       Operand{AddressingMode::Direct, 0},
                       Operand{AddressingMode::Direct, 0}};
}

auto make_instruction(Opcode opcode,
                      AddressingMode mode_a, std::int32_t value_a,
                      AddressingMode mode_b, std::int32_t value_b) -> Instruction {
    return Instruction{opcode, std::nullopt,
                       Operand{mode_a, value_a},
                       Operand{mode_b, value_b}};
}

auto make_modified_instruction(Opcode opcode, Modifier modifier,
                               AddressingMode mode_a, std::int32_t value_a,
                               AddressingMode mode_b, std::int32_t value_b)
    -> Instruction {
    return Instruction{opcode, modifier,
                       Operand{mode_a, value_a},
                       Operand{mode_b, value_b}};
}

auto make_warrior_with_code(std::int32_t warrior_id,
                             std::vector<Instruction> code) -> Warrior {
    return Warrior(warrior_id, std::move(code));
}

}

TEST(VirtualMachineTest, IsGameOverWithNoWarriors) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    EXPECT_TRUE(vm.is_game_over());
}

TEST(VirtualMachineTest, GameContinuesWithSingleAliveWarrior) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);

    EXPECT_FALSE(vm.is_game_over());
}

TEST(VirtualMachineTest, SingleWarriorRunsUntilMaxCycles) {
    Core core(100);
    VirtualMachine vm(std::move(core), 5);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);

    vm.run();

    EXPECT_TRUE(vm.is_game_over());
    EXPECT_EQ(vm.get_current_cycle(), 5u);
    EXPECT_TRUE(vm.get_warrior(0).is_alive());
}

TEST(VirtualMachineTest, IsGameOverMaxCyclesReached) {
    Core core(100);
    VirtualMachine vm(std::move(core), 2);

    auto first_warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(first_warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    EXPECT_FALSE(vm.is_game_over());

    vm.step();
    vm.step();

    EXPECT_TRUE(vm.is_game_over());
}

TEST(VirtualMachineTest, LoadWarriorWritesToCore) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::MOV, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 1),
        make_instruction(Opcode::ADD, AddressingMode::Immediate, 5,
                         AddressingMode::Direct, 3)
    });
    vm.load_warrior(std::move(warrior), 10);

    EXPECT_EQ(vm.get_core().read(10).opcode, Opcode::MOV);
    EXPECT_EQ(vm.get_core().read(11).opcode, Opcode::ADD);
    EXPECT_EQ(vm.get_cell_owner(10), 1);
    EXPECT_EQ(vm.get_cell_owner(11), 1);
    EXPECT_EQ(vm.get_cell_owner(12), -1);
}

TEST(VirtualMachineTest, DatKillsThread) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto first_warrior = make_warrior_with_code(1, {make_dat()});
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(first_warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    EXPECT_FALSE(vm.is_game_over());

    vm.step();

    EXPECT_TRUE(vm.is_game_over());
    auto winner = vm.get_winner_id();
    ASSERT_TRUE(winner.has_value());
    EXPECT_EQ(winner.value(), 2);
}

TEST(VirtualMachineTest, MovImmediateWritesBValue) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::MOV, AddressingMode::Immediate, 42,
                         AddressingMode::Direct, 5),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_core().read(5).b.value, 42);
}

TEST(VirtualMachineTest, MovDirectCopiesInstruction) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::MOV, AddressingMode::Direct, 1,
                         AddressingMode::Direct, 2),
        make_instruction(Opcode::ADD, AddressingMode::Immediate, 7,
                         AddressingMode::Direct, 3)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_core().read(2).opcode, Opcode::ADD);
    EXPECT_EQ(vm.get_core().read(2).a.value, 7);
}

TEST(VirtualMachineTest, AddImmediateAddsToBValue) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::ADD, AddressingMode::Immediate, 10,
                         AddressingMode::Direct, 1),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 5)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_core().read(1).b.value, 15);
}

TEST(VirtualMachineTest, SubImmediateSubtractsFromBValue) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::SUB, AddressingMode::Immediate, 3,
                         AddressingMode::Direct, 1),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 10)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_core().read(1).b.value, 7);
}

TEST(VirtualMachineTest, JmpChangesExecutionAddress) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, -1,
                         AddressingMode::Direct, 0)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 5);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 4);
}

TEST(VirtualMachineTest, JmzJumpsWhenZero) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMZ, AddressingMode::Direct, 2,
                         AddressingMode::Immediate, 0),
        make_dat()
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
}

TEST(VirtualMachineTest, JmnJumpsWhenNonZero) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMN, AddressingMode::Direct, 2,
                         AddressingMode::Immediate, 5),
        make_dat()
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
}

TEST(VirtualMachineTest, DjnDecrementsAndJumps) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::DJN, AddressingMode::Direct, -1,
                         AddressingMode::Direct, 1),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 3)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 10);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_core().read(11).b.value, 2);
    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 9);
}

TEST(VirtualMachineTest, CmpSkipsWhenEqual) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::CMP, AddressingMode::Immediate, 0,
                         AddressingMode::Direct, 2),
        make_dat(),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
}

TEST(VirtualMachineTest, SltSkipsWhenLessThan) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::SLT, AddressingMode::Immediate, 1,
                         AddressingMode::Direct, 2),
        make_dat(),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 5)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
}

TEST(VirtualMachineTest, GetWinnerIdReturnsNulloptOnDraw) {
    Core core(100);
    VirtualMachine vm(std::move(core), 2);

    auto first_warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(first_warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.run();

    EXPECT_TRUE(vm.is_game_over());
    auto winner = vm.get_winner_id();
    EXPECT_FALSE(winner.has_value());
}

TEST(VirtualMachineTest, CyclicAddressWrapping) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::MOV, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 1)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 99);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_core().read(0).opcode, Opcode::MOV);
}

TEST(VirtualMachineTest, TurnRotationBetweenWarriors) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto first_warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(first_warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();
    EXPECT_EQ(vm.get_current_cycle(), 1);

    vm.step();
    EXPECT_EQ(vm.get_current_cycle(), 2);
}

TEST(VirtualMachineTest, SplSpawnsThreadAndKeepsContinuationFirst) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::SPL, AddressingMode::Direct, 2,
                         AddressingMode::Direct, 0),
        make_dat(),
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();
    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 1);

    vm.step();
    vm.step();

    EXPECT_TRUE(vm.get_warrior(0).is_alive());
    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
}

TEST(VirtualMachineTest, MovExplicitModifiersRouteFields) {
    struct Case {
        Modifier modifier;
        std::int32_t expected_a;
        std::int32_t expected_b;
        Opcode expected_opcode;
    };

    const Case cases[] = {
        {Modifier::A, 7, 2, Opcode::DAT},
        {Modifier::B, 1, 8, Opcode::DAT},
        {Modifier::AB, 1, 7, Opcode::DAT},
        {Modifier::BA, 8, 2, Opcode::DAT},
        {Modifier::F, 7, 8, Opcode::DAT},
        {Modifier::X, 8, 7, Opcode::DAT},
        {Modifier::I, 7, 8, Opcode::ADD},
    };

    for (const auto &[modifier, expected_a, expected_b, expected_opcode] :
         cases) {
        SCOPED_TRACE(static_cast<int>(modifier));
        Core core(100);
        VirtualMachine vm(std::move(core), 1000);

        auto warrior = make_warrior_with_code(1, {
            make_modified_instruction(Opcode::MOV, modifier,
                                      AddressingMode::Direct, 1,
                                      AddressingMode::Direct, 2),
            make_modified_instruction(Opcode::ADD, Modifier::F,
                                      AddressingMode::Direct, 7,
                                      AddressingMode::Direct, 8),
            make_modified_instruction(Opcode::DAT, Modifier::B,
                                      AddressingMode::Direct, 1,
                                      AddressingMode::Direct, 2)
        });
        auto second_warrior = make_warrior_with_code(2, {
            make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                             AddressingMode::Direct, 0)
        });
        vm.load_warrior(std::move(warrior), 0);
        vm.load_warrior(std::move(second_warrior), 50);

        vm.step();

        const auto target = vm.get_core().read(2);
        EXPECT_EQ(target.opcode, expected_opcode);
        EXPECT_EQ(target.a.value, expected_a);
        EXPECT_EQ(target.b.value, expected_b);
    }
}

TEST(VirtualMachineTest, AddExplicitModifiersRouteFields) {
    struct Case {
        Modifier modifier;
        std::int32_t expected_a;
        std::int32_t expected_b;
    };

    const Case cases[] = {
        {Modifier::A, 13, 20},
        {Modifier::B, 10, 25},
        {Modifier::AB, 10, 23},
        {Modifier::BA, 15, 20},
        {Modifier::F, 13, 25},
        {Modifier::X, 15, 23},
        {Modifier::I, 13, 25},
    };

    for (const auto &[modifier, expected_a, expected_b] : cases) {
        SCOPED_TRACE(static_cast<int>(modifier));
        Core core(100);
        VirtualMachine vm(std::move(core), 1000);

        auto warrior = make_warrior_with_code(1, {
            make_modified_instruction(Opcode::ADD, modifier,
                                      AddressingMode::Direct, 1,
                                      AddressingMode::Direct, 2),
            make_instruction(Opcode::DAT, AddressingMode::Direct, 3,
                             AddressingMode::Direct, 5),
            make_instruction(Opcode::DAT, AddressingMode::Direct, 10,
                             AddressingMode::Direct, 20)
        });
        auto second_warrior = make_warrior_with_code(2, {
            make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                             AddressingMode::Direct, 0)
        });
        vm.load_warrior(std::move(warrior), 0);
        vm.load_warrior(std::move(second_warrior), 50);

        vm.step();

        const auto target = vm.get_core().read(2);
        EXPECT_EQ(target.a.value, expected_a);
        EXPECT_EQ(target.b.value, expected_b);
    }
}

TEST(VirtualMachineTest, SubXModifierRoutesCrossFields) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_modified_instruction(Opcode::SUB, Modifier::X,
                                  AddressingMode::Direct, 1,
                                  AddressingMode::Direct, 2),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 3,
                         AddressingMode::Direct, 5),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 10,
                         AddressingMode::Direct, 20)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    const auto target = vm.get_core().read(2);
    EXPECT_EQ(target.a.value, 5);
    EXPECT_EQ(target.b.value, 17);
}

TEST(VirtualMachineTest, CmpIModifierComparesWholeInstruction) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto source = make_modified_instruction(Opcode::ADD, Modifier::AB,
                                            AddressingMode::Direct, 4,
                                            AddressingMode::IndirectB, 5);
    auto warrior = make_warrior_with_code(1, {
        make_modified_instruction(Opcode::CMP, Modifier::I,
                                  AddressingMode::Direct, 1,
                                  AddressingMode::Direct, 2),
        source,
        source
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
}

TEST(VirtualMachineTest, CmpAndSltCrossModifiersRequireBothPairs) {
    {
        Core core(100);
        VirtualMachine vm(std::move(core), 1000);

        auto warrior = make_warrior_with_code(1, {
            make_modified_instruction(Opcode::CMP, Modifier::X,
                                      AddressingMode::Direct, 1,
                                      AddressingMode::Direct, 2),
            make_instruction(Opcode::DAT, AddressingMode::Direct, 1,
                             AddressingMode::Direct, 2),
            make_instruction(Opcode::DAT, AddressingMode::Direct, 2,
                             AddressingMode::Direct, 1)
        });
        auto second_warrior = make_warrior_with_code(2, {
            make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                             AddressingMode::Direct, 0)
        });
        vm.load_warrior(std::move(warrior), 0);
        vm.load_warrior(std::move(second_warrior), 50);

        vm.step();

        EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
    }

    {
        Core core(100);
        VirtualMachine vm(std::move(core), 1000);

        auto warrior = make_warrior_with_code(1, {
            make_modified_instruction(Opcode::SLT, Modifier::X,
                                      AddressingMode::Direct, 1,
                                      AddressingMode::Direct, 2),
            make_instruction(Opcode::DAT, AddressingMode::Direct, 1,
                             AddressingMode::Direct, 2),
            make_instruction(Opcode::DAT, AddressingMode::Direct, 3,
                             AddressingMode::Direct, 4)
        });
        auto second_warrior = make_warrior_with_code(2, {
            make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                             AddressingMode::Direct, 0)
        });
        vm.load_warrior(std::move(warrior), 0);
        vm.load_warrior(std::move(second_warrior), 50);

        vm.step();

        EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 2);
    }
}

TEST(VirtualMachineTest, JmzFRequiresAllSelectedFieldsToBeZero) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_modified_instruction(Opcode::JMZ, Modifier::F,
                                  AddressingMode::Direct, 3,
                                  AddressingMode::Direct, 2),
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 1)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 1);
}

TEST(VirtualMachineTest, JmnFJumpsWhenAnySelectedFieldIsNonZero) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_modified_instruction(Opcode::JMN, Modifier::F,
                                  AddressingMode::Direct, 3,
                                  AddressingMode::Direct, 2),
        make_dat(),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 1)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 3);
}

TEST(VirtualMachineTest, DjnFDecrementsBothFieldsAndJumpsIfAnyRemainNonZero) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_modified_instruction(Opcode::DJN, Modifier::F,
                                  AddressingMode::Direct, -1,
                                  AddressingMode::Direct, 1),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 1,
                         AddressingMode::Direct, 2)
    });
    auto second_warrior = make_warrior_with_code(2, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 10);
    vm.load_warrior(std::move(second_warrior), 50);

    vm.step();

    const auto target = vm.get_core().read(11);
    EXPECT_EQ(target.a.value, 0);
    EXPECT_EQ(target.b.value, 1);
    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 9);
}

TEST(VirtualMachineTest, ImmediateDestinationResolvesToCurrentInstruction) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::ADD, AddressingMode::Immediate, 3,
                         AddressingMode::Immediate, 5)
    });
    vm.load_warrior(std::move(warrior), 0);

    vm.step();

    EXPECT_EQ(vm.get_core().read(0).b.value, 8);
    EXPECT_EQ(vm.get_core().read(5).b.value, 0);
    EXPECT_EQ(vm.get_cell_owner(5), -1);
}

TEST(VirtualMachineTest, MovImmediateDestinationWritesToSelf) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_modified_instruction(Opcode::MOV, Modifier::AB,
                                  AddressingMode::Immediate, 7,
                                  AddressingMode::Immediate, 3)
    });
    vm.load_warrior(std::move(warrior), 0);

    vm.step();

    EXPECT_EQ(vm.get_core().read(0).b.value, 7);
    EXPECT_EQ(vm.get_core().read(3).opcode, Opcode::DAT);
    EXPECT_EQ(vm.get_core().read(3).b.value, 0);
    EXPECT_EQ(vm.get_cell_owner(3), -1);
}

TEST(VirtualMachineTest, JmpImmediateOperandLoopsOnSelf) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Immediate, 5,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);

    vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 0);
}

TEST(VirtualMachineTest, SplThreadCountIsCapped) {
    Core core(100);
    VirtualMachine vm(std::move(core), 100000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::SPL, AddressingMode::Direct, 1,
                         AddressingMode::Direct, 0),
        make_instruction(Opcode::JMP, AddressingMode::Direct, -1,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 0);

    for (std::size_t step_index = 0; step_index < 500; ++step_index)
        vm.step();

    EXPECT_EQ(vm.get_warrior(0).get_thread_count(),
              VirtualMachine::kMaxThreadsPerWarrior);
}

TEST(VirtualMachineTest, MovSourceSnapshotTakenBeforeDestinationSideEffects) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::MOV, AddressingMode::Direct, 1,
                         AddressingMode::PredecrementB, 1),
        make_instruction(Opcode::DAT, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 5)
    });
    vm.load_warrior(std::move(warrior), 0);

    vm.step();

    EXPECT_EQ(vm.get_core().read(1).b.value, 4);
    EXPECT_EQ(vm.get_core().read(5).opcode, Opcode::DAT);
    EXPECT_EQ(vm.get_core().read(5).b.value, 5);
}

TEST(VirtualMachineTest, PointerSideEffectsClaimCellOwnership) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::MOV, AddressingMode::Direct, 0,
                         AddressingMode::PredecrementB, 5)
    });
    vm.load_warrior(std::move(warrior), 0);

    vm.step();

    EXPECT_EQ(vm.get_cell_owner(5), 1);
}

TEST(VirtualMachineTest, LoadAddressIsNormalizedForInitialThread) {
    Core core(100);
    VirtualMachine vm(std::move(core), 1000);

    auto warrior = make_warrior_with_code(1, {
        make_instruction(Opcode::JMP, AddressingMode::Direct, 0,
                         AddressingMode::Direct, 0)
    });
    vm.load_warrior(std::move(warrior), 105);

    EXPECT_EQ(vm.get_warrior(0).get_next_instruction_pointer(), 5);
}
