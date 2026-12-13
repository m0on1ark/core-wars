#include "vm.hpp"
#include <algorithm>
#include <utility>

namespace {

template <typename FieldOperation>
void apply_to_selected_fields(Modifier modifier, Instruction &target,
                              const Instruction &source,
                              FieldOperation &&operation) {
  switch (modifier) {
  case Modifier::A:
    target.a.value = operation(target.a.value, source.a.value);
    break;
  case Modifier::B:
    target.b.value = operation(target.b.value, source.b.value);
    break;
  case Modifier::AB:
    target.b.value = operation(target.b.value, source.a.value);
    break;
  case Modifier::BA:
    target.a.value = operation(target.a.value, source.b.value);
    break;
  case Modifier::F:
  case Modifier::I:
    target.a.value = operation(target.a.value, source.a.value);
    target.b.value = operation(target.b.value, source.b.value);
    break;
  case Modifier::X:
    target.b.value = operation(target.b.value, source.a.value);
    target.a.value = operation(target.a.value, source.b.value);
    break;
  }
}

template <typename FieldTransform>
void transform_selected_fields(Modifier modifier, Instruction &cell,
                               FieldTransform &&transform) {
  apply_to_selected_fields(
      modifier, cell, cell,
      [&transform](std::int32_t destination_field, std::int32_t) {
        return transform(destination_field);
      });
}

template <typename FieldPredicate>
auto selected_fields_satisfy(Modifier modifier, const Instruction &source,
                             const Instruction &target,
                             FieldPredicate &&predicate) -> bool {
  switch (modifier) {
  case Modifier::A:
    return predicate(source.a.value, target.a.value);
  case Modifier::B:
    return predicate(source.b.value, target.b.value);
  case Modifier::AB:
    return predicate(source.a.value, target.b.value);
  case Modifier::BA:
    return predicate(source.b.value, target.a.value);
  case Modifier::F:
  case Modifier::I:
    return predicate(source.a.value, target.a.value) &&
           predicate(source.b.value, target.b.value);
  case Modifier::X:
    return predicate(source.a.value, target.b.value) &&
           predicate(source.b.value, target.a.value);
  }
  return false;
}

auto selected_fields_are_zero(Modifier modifier, const Instruction &cell)
    -> bool {
  switch (modifier) {
  case Modifier::A:
  case Modifier::BA:
    return cell.a.value == 0;
  case Modifier::B:
  case Modifier::AB:
    return cell.b.value == 0;
  case Modifier::F:
  case Modifier::X:
  case Modifier::I:
    return cell.a.value == 0 && cell.b.value == 0;
  }
  return cell.b.value == 0;
}

}

auto VirtualMachine::resolve_modifier(
    Opcode opcode, AddressingMode a_mode, AddressingMode b_mode,
    std::optional<Modifier> explicit_modifier) -> Modifier {
  if (explicit_modifier.has_value())
    return explicit_modifier.value();

  const bool a_immediate = a_mode == AddressingMode::Immediate;
  const bool b_immediate = b_mode == AddressingMode::Immediate;

  switch (opcode) {
  case Opcode::MOV:
  case Opcode::CMP:
    if (a_immediate)
      return Modifier::AB;
    if (b_immediate)
      return Modifier::B;
    return Modifier::I;

  case Opcode::ADD:
  case Opcode::SUB:
    if (a_immediate)
      return Modifier::AB;
    if (b_immediate)
      return Modifier::B;
    return Modifier::F;

  case Opcode::SLT:
    return a_immediate ? Modifier::AB : Modifier::B;

  case Opcode::DAT:
    return Modifier::F;

  case Opcode::JMP:
  case Opcode::JMZ:
  case Opcode::JMN:
  case Opcode::DJN:
  case Opcode::SPL:
    return Modifier::B;
  }
  return Modifier::B;
}

VirtualMachine::VirtualMachine(Core core_board, std::uint32_t max_cycles_value)
    : core(std::move(core_board)), current_cycle(0), max_cycles(max_cycles_value),
      cell_owner(static_cast<std::size_t>(core.size()), -1) {}

auto VirtualMachine::is_game_over() const noexcept -> bool {
  if (warriors.empty())
    return true;
  if (current_cycle >= max_cycles)
    return true;
  const auto alive_count = std::ranges::count_if(
      warriors, [](const Warrior &warrior) { return warrior.is_alive(); });
  if (alive_count == 0)
    return true;
  return warriors.size() > 1 && alive_count == 1;
}

auto VirtualMachine::get_winner_id() const noexcept
    -> std::optional<std::int32_t> {
  std::optional<std::int32_t> winner = std::nullopt;
  std::size_t alive_count = 0;

  for (const auto &warrior : warriors) {
    if (warrior.is_alive()) {
      winner = warrior.get_id();
      alive_count++;
    }
  }

  return (alive_count == 1) ? winner : std::nullopt;
}

void VirtualMachine::load_warrior(Warrior warrior, std::int32_t load_address) {
  const auto &code = warrior.get_code();
  const std::int32_t warrior_id = warrior.get_id();

  for (std::size_t instruction_offset = 0; instruction_offset < code.size();
       ++instruction_offset) {
    const std::int32_t cell_address = core.normalize(
        load_address + static_cast<std::int32_t>(instruction_offset));
    write_with_ownership(cell_address, code[instruction_offset], warrior_id);
  }

  warrior.add_thread(core.normalize(load_address));
  warriors.push_back(std::move(warrior));
  turn_queue.push(warriors.size() - 1);
}

void VirtualMachine::run() {
  while (!is_game_over()) {
    step();
  }
}

void VirtualMachine::step() {
  if (is_game_over() || turn_queue.empty())
    return;

  const std::size_t warrior_index = turn_queue.front();
  turn_queue.pop();

  Warrior &warrior = warriors[warrior_index]; 
  const std::int32_t program_counter = warrior.get_next_instruction_pointer();
  const Instruction current_instruction = core.read(program_counter);

  execute_instruction(warrior, program_counter, current_instruction);

  if (warrior.is_alive())
    turn_queue.push(warrior_index);

  current_cycle++;
}

auto VirtualMachine::resolve_operand_address(std::int32_t program_counter,
                                             const Operand &operand,
                                             std::int32_t owner_id)
    -> std::int32_t {
  switch (operand.mode) {
  case AddressingMode::Immediate:
    return program_counter;

  case AddressingMode::Direct:
    return core.normalize(program_counter + operand.value);

  case AddressingMode::IndirectA: {
    std::int32_t pointer = core.normalize(program_counter + operand.value);
    return core.normalize(pointer + core.read(pointer).a.value);
  }

  case AddressingMode::IndirectB: {
    std::int32_t pointer = core.normalize(program_counter + operand.value);
    return core.normalize(pointer + core.read(pointer).b.value);
  }

  case AddressingMode::PredecrementA: {
    std::int32_t pointer = core.normalize(program_counter + operand.value);
    Instruction cell = core.read(pointer);
    cell.a.value = core.normalize(cell.a.value - 1);
    write_with_ownership(pointer, cell, owner_id);
    return core.normalize(pointer + cell.a.value);
  }

  case AddressingMode::PredecrementB: {
    std::int32_t pointer = core.normalize(program_counter + operand.value);
    Instruction cell = core.read(pointer);
    cell.b.value = core.normalize(cell.b.value - 1);
    write_with_ownership(pointer, cell, owner_id);
    return core.normalize(pointer + cell.b.value);
  }

  case AddressingMode::PostincrementA: {
    std::int32_t pointer = core.normalize(program_counter + operand.value);
    Instruction cell = core.read(pointer);
    std::int32_t resolved = core.normalize(pointer + cell.a.value);
    cell.a.value = core.normalize(cell.a.value + 1);
    write_with_ownership(pointer, cell, owner_id);
    return resolved;
  }

  case AddressingMode::PostincrementB: {
    std::int32_t pointer = core.normalize(program_counter + operand.value);
    Instruction cell = core.read(pointer);
    std::int32_t resolved = core.normalize(pointer + cell.b.value);
    cell.b.value = core.normalize(cell.b.value + 1);
    write_with_ownership(pointer, cell, owner_id);
    return resolved;
  }
  }
  return program_counter;
}

void VirtualMachine::write_with_ownership(std::int32_t address,
                                          const Instruction &instruction,
                                          std::int32_t owner_id) {
  const std::int32_t normalized_address = core.normalize(address);
  core.write(normalized_address, instruction);
  cell_owner[static_cast<std::size_t>(normalized_address)] = owner_id;
}

void VirtualMachine::advance_thread(Warrior &warrior,
                                    std::int32_t program_counter,
                                    std::int32_t offset) {
  warrior.advance_current_thread(core.normalize(program_counter + offset));
}

void VirtualMachine::execute_move(Warrior &warrior,
                                  const ExecutionContext &context) {
  const Instruction &source = context.source_instruction;
  if (context.modifier == Modifier::I) {
    write_with_ownership(context.destination_address, source,
                         context.owner_id);
  } else {
    Instruction target = core.read(context.destination_address);
    apply_to_selected_fields(
        context.modifier, target, source,
        [](std::int32_t, std::int32_t source_field) { return source_field; });
    write_with_ownership(context.destination_address, target,
                         context.owner_id);
  }
  advance_thread(warrior, context.program_counter, 1);
}

void VirtualMachine::execute_arithmetic(Warrior &warrior,
                                        const ExecutionContext &context,
                                        Opcode opcode) {
  const Instruction &source = context.source_instruction;
  Instruction target = core.read(context.destination_address);
  apply_to_selected_fields(
      context.modifier, target, source,
      [&](std::int32_t destination_field, std::int32_t source_field) {
        return opcode == Opcode::ADD
                   ? core.normalize(destination_field + source_field)
                   : core.normalize(destination_field - source_field);
      });
  write_with_ownership(context.destination_address, target, context.owner_id);
  advance_thread(warrior, context.program_counter, 1);
}

void VirtualMachine::execute_conditional_jump(
    Warrior &warrior, const ExecutionContext &context,
    const Instruction &current_instruction) {
  const bool tested_fields_zero =
      (current_instruction.b.mode == AddressingMode::Immediate)
          ? current_instruction.b.value == 0
          : selected_fields_are_zero(context.modifier,
                                     core.read(context.destination_address));
  const bool should_jump = (current_instruction.opcode == Opcode::JMZ)
                               ? tested_fields_zero
                               : !tested_fields_zero;
  if (should_jump)
    warrior.advance_current_thread(context.source_address);
  else
    advance_thread(warrior, context.program_counter, 1);
}

void VirtualMachine::execute_decrement_jump(Warrior &warrior,
                                            const ExecutionContext &context) {
  Instruction target = core.read(context.destination_address);
  transform_selected_fields(context.modifier, target,
                            [this](std::int32_t field_value) {
                              return core.normalize(field_value - 1);
                            });
  write_with_ownership(context.destination_address, target, context.owner_id);
  if (selected_fields_are_zero(context.modifier, target))
    advance_thread(warrior, context.program_counter, 1);
  else
    warrior.advance_current_thread(context.source_address);
}

void VirtualMachine::execute_comparison(Warrior &warrior,
                                        const ExecutionContext &context,
                                        Opcode opcode) {
  const Instruction &source = context.source_instruction;
  const Instruction target = core.read(context.destination_address);
  bool should_skip = false;
  if (opcode == Opcode::CMP) {
    should_skip =
        (context.modifier == Modifier::I)
            ? source == target
            : selected_fields_satisfy(
                  context.modifier, source, target,
                  [](std::int32_t source_field, std::int32_t target_field) {
                    return source_field == target_field;
                  });
  } else {
    should_skip = selected_fields_satisfy(
        context.modifier, source, target,
        [](std::int32_t source_field, std::int32_t target_field) {
          return source_field < target_field;
        });
  }
  advance_thread(warrior, context.program_counter, should_skip ? 2 : 1);
}

void VirtualMachine::execute_instruction(
    Warrior &warrior, std::int32_t program_counter,
    const Instruction &current_instruction) {
  const std::int32_t owner_id = warrior.get_id();
  const std::int32_t source_address = resolve_operand_address(
      program_counter, current_instruction.a, owner_id);
  const Instruction source_instruction = core.read(source_address);
  const std::int32_t destination_address = resolve_operand_address(
      program_counter, current_instruction.b, owner_id);
  const ExecutionContext context{
      program_counter,
      source_address,
      destination_address,
      owner_id,
      resolve_modifier(current_instruction.opcode, current_instruction.a.mode,
                       current_instruction.b.mode,
                       current_instruction.modifier),
      source_instruction};

  switch (current_instruction.opcode) {
  case Opcode::DAT:
    warrior.kill_current_thread();
    return;

  case Opcode::MOV:
    execute_move(warrior, context);
    break;

  case Opcode::ADD:
  case Opcode::SUB:
    execute_arithmetic(warrior, context, current_instruction.opcode);
    break;

  case Opcode::JMP:
    warrior.advance_current_thread(context.source_address);
    break;

  case Opcode::JMZ:
  case Opcode::JMN:
    execute_conditional_jump(warrior, context, current_instruction);
    break;

  case Opcode::DJN:
    execute_decrement_jump(warrior, context);
    break;

  case Opcode::CMP:
  case Opcode::SLT:
    execute_comparison(warrior, context, current_instruction.opcode);
    break;

  case Opcode::SPL:
    advance_thread(warrior, context.program_counter, 1);
    if (warrior.get_thread_count() < kMaxThreadsPerWarrior)
      warrior.add_thread(context.source_address);
    break;
  }
}
