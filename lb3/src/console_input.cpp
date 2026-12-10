#include <iostream>

#include "console_input.h"
#include "json.hpp"

#include <fstream>
#include <set>
#include <stdexcept>

ConsoleInput::ConsoleInput() {
    try {
        std::ifstream file("jsons/controls.json");

        if (!file) {
            throw std::runtime_error(
                "Не удалось открыть jsons/controls.json"
            );
        }

        nlohmann::json data;
        file >> data;

        auto loaded = controls_;
        std::set<char> used;

        for (auto& [action, key] : loaded) {
            std::string value = data.at(action).get<std::string>();

            // if (value.size() != 1 || value[0] <= ' ' || value[0] > '~') {
            //     throw std::runtime_error(
            //         "Неверная клавиша: " + action
            //     );
            // }

            // if (!used.insert(value[0]).second) {
            //     throw std::runtime_error(
            //         "Повторяющаяся клавиша: " + value
            //     );
            // }

            if (value.size() != 1 ||
                !used.insert(value[0]).second) {
                std::cout << "Неверные настройки управления. "
                             "Используются стандартные.\n";
                return;
            }


            key = value[0];
        }

        controls_ = loaded;

    } catch (const std::exception& e) {
        std::cout << e.what() << '\n';
        std::cout << "Ошибка загрузки jsons/controls.json. Используется стандартное управление.\n";
    }
}

std::unique_ptr<ICommand>
ConsoleInput::ReadCommand(Level& level, char command) {
    if (command == controls_.at("end_turn")) {
        return std::make_unique<EndTurnCommand>(level);
    }

    if (command == controls_.at("inventory")) {
        return ReadItemCommand(level);
    }

    for (int i = 0; i < 4; ++i) {
        if (command == controls_.at("ability" + std::to_string(i + 1))) {
            return ReadAbilityCommand(level, '1' + i);
        }
    }

    auto cmd = ReadMoveCommand(level, command);

    if (!cmd) {
        std::cout << "Неизвестная команда.\n";
    }

    return cmd;
}

char ConsoleInput::ReadKey() {
    std::cout << "\nКоманда: ";

    char command;
    if (!(std::cin >> command) || command == 'q') {
        return controls_.at("exit");
    }

    std::cout << "\n\n";

    return command;
}

AbilityKind ConsoleInput::ChooseAbility(const Robot& robot,bool rank_up, const ConsoleRenderer& renderer) {
    
    bool selected = false;
    AbilityKind selected_kind{};

    while (!selected) {
        renderer.RenderAbilityChoice(robot, rank_up);
        // choosing
        int choice;
        if (!(std::cin >> choice) || choice < 1 || choice > 4) {
            std::cout << "Введите число от 1 до 4.\n";
            std::cin.clear();
            std::cin.ignore(1000, '\n');
            continue;
        }

        selected_kind = static_cast<AbilityKind>(choice - 1);
        selected = true;

        if (rank_up) {
            for (const auto& ability : robot.GetAbilities()) {
                if (ability->GetName() == AbilityName(selected_kind)) {
                    selected = ability->IsUpgradable();
                    break;
                }
            }
        }

        if (!selected) {
            std::cout << "Эта способность уже улучшена до предела.\n";
            std::cin.clear();
            std::cin.ignore(1000, '\n');
        }
    }
    return selected_kind;
}

bool ConsoleInput::IsExit(char command) const {
    return command == controls_.at("exit");
}

bool ConsoleInput::IsToggleMode(char command) const {
    return command == controls_.at("toggle_mode");
}

std::unique_ptr<ICommand> ConsoleInput::ReadMoveCommand (Level& level, char command) {

    if (command == controls_.at("up"))
        return std::make_unique<MoveCommand>(level, Direction::kUp);

    if (command == controls_.at("down"))
        return std::make_unique<MoveCommand>(level, Direction::kDown);

    if (command == controls_.at("left"))
        return std::make_unique<MoveCommand>(level, Direction::kLeft);

    if (command == controls_.at("right"))
        return std::make_unique<MoveCommand>(level, Direction::kRight);

    return nullptr;
}

std::unique_ptr<ICommand>ConsoleInput::ReadItemCommand(Level& level) {
    const auto& inv = level.GetInventory();

    if (inv.empty()) {
        std::cout << "Инвентарь пуст.\n";
        return nullptr;
    }

    for (std::size_t i = 0; i < inv.size(); ++i) {
        std::cout << i + 1 << " - " << inv[i].GetName() << '\n';
    }

    std::cout << "Использовать (0 — отмена): ";

    int idx;

    if (!(std::cin >> idx)) {
        std::cin.clear(); // очищение ввода (неправильных символов во входном потоке)
        std::cin.ignore(1000, '\n'); // пропуск 1000 неправильных символов(или до конца строки)
                    
        return nullptr;
    }

    if (idx >= 1) {
        return std::make_unique<UseItemCommand>(level, idx - 1);
    }

    return nullptr;
}

std::unique_ptr<AbilityCommand>
ConsoleInput::ReadAbilityCommand(Level& level, char command) {
    auto& player = level.GetPlayer();

    AbilityKind kind = static_cast<AbilityKind>(command - '1');

    int x = 0, y = 0;

    if (kind == AbilityKind::kRangedStrike || kind == AbilityKind::kTeleport) {

        std::cout << "Направление ("
                  << controls_.at("up") << '/'
                  << controls_.at("left") << '/'
                  << controls_.at("down") << '/'
                  << controls_.at("right") << "): ";

        char dir;
        if (!(std::cin >> dir)) {
            return nullptr;
        }

        int max_steps = 0;

        for (const auto& ability : player.GetAbilities()) {
            if (ability->GetName() == AbilityName(kind)) {
                max_steps = ability->GetRange();
                break;
            }
        }

        if (max_steps == 0) {
            std::cout << "Эта способность недоступна.\n";
            return nullptr;
        }

        std::cout << "Клеток (1-" << max_steps << "): ";

        int steps;

        if (!(std::cin >> steps) ||
            steps < 1 || steps > max_steps) {

            std::cout << "Неверное количество.\n";
            std::cin.clear(); // очищение ввода (неправильных символов во входном потоке)
            std::cin.ignore(1000, '\n'); // пропуск 1000 неправильных символов(или до конца строки)

            return nullptr;
        }

        int dx = 0, dy = 0;

        if (dir == controls_.at("up"))
            dy = -steps;
        else if (dir == controls_.at("down"))
            dy = steps;
        else if (dir == controls_.at("left"))
            dx = -steps;
        else if (dir == controls_.at("right"))
            dx = steps;
        else {
            std::cout << "Неверное направление.\n";
            return nullptr;
        }

        x = player.GetX() + dx;
        y = player.GetY() + dy;
    }

    return std::make_unique<AbilityCommand>(level, kind, x, y);
}