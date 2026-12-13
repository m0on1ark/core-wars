#include "core.hpp"
#include "warrior.hpp"
#include "parser.hpp"
#include "vm.hpp"
#include "visualizer.hpp"
#include <chrono>
#include <cstdint>
#include <print>
#include <fstream>
#include <sstream>
#include <thread>

namespace {

constexpr std::int32_t kCoreSize = 800;
constexpr std::uint32_t kMaxCycles = 10000;
constexpr std::int32_t kFirstWarriorLoadAddress = 0;
constexpr std::int32_t kSecondWarriorLoadAddress = 400;
constexpr std::size_t kVisualizerColumns = 64;
constexpr auto kFrameDelay = std::chrono::milliseconds(25);

}

auto read_file(const std::string& path) -> std::string {
    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + path);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

auto main(int argc, char* argv[]) -> int {
    std::string warrior_code_first;
    std::string warrior_code_second;

    if (argc == 3) {
        try {
            warrior_code_first = read_file(argv[1]);
            warrior_code_second = read_file(argv[2]);
        } catch (const std::exception& error) {
            std::println(stderr, "{}", error.what());
            return 1;
        }
    } else if (argc == 1) {
        try {
            warrior_code_first = read_file("warriors/imp.red");
            warrior_code_second = read_file("warriors/dwarf.red");
        } catch (const std::exception& error) {
            std::println(stderr, "{}", error.what());
            std::println(stderr, "Usage: ./core_wars warrior1.red warrior2.red");
            return 1;
        }
    } else {
        std::println(stderr, "Usage: ./core_wars warrior1.red warrior2.red");
        return 1;
    }

    try {
        auto instructions_first = Parser::parse_warrior(warrior_code_first);
        auto instructions_second = Parser::parse_warrior(warrior_code_second);

        Warrior first_warrior(1, instructions_first);
        Warrior second_warrior(2, instructions_second);

        Core core(kCoreSize);
        VirtualMachine vm(std::move(core), kMaxCycles);

        vm.load_warrior(std::move(first_warrior), kFirstWarriorLoadAddress);
        vm.load_warrior(std::move(second_warrior), kSecondWarriorLoadAddress);

        ConsoleVisualizer visualizer(kVisualizerColumns, kFrameDelay);
        visualizer.render(vm);
        std::this_thread::sleep_for(visualizer.get_frame_delay());
        while (!vm.is_game_over()) {
            vm.step();
            visualizer.render(vm);
            std::this_thread::sleep_for(visualizer.get_frame_delay());
        }

        if (auto winner = vm.get_winner_id()) {
            std::print("\nWinner: Warrior {}", *winner);
            if (argc == 3)
                std::print(" ({})", (*winner == 1 ? argv[1] : argv[2]));
            std::println("");
        } else {
            std::println("\nDraw!");
        }

    } catch (const std::exception& error) {
        std::println(stderr, "Error: {}", error.what());
        return 1;
    }

    return 0;
}