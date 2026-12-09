#include <iostream>
#include "console_renderer.h"
#include "game.h"


using namespace lab2;

int main() {
    Game game(15, 15);
    ConsoleRenderer renderer(game);
    auto& player = game.GetPlayer();
    game.ConfigureDemo(renderer.ChooseAbility(player, false));
    bool ability_failed = false;

    for(int lastRank = player.GetRank(); player.IsAlive() && !game.IsLevelComplete();)
    {
        renderer.Render();

        std::cout << "\nСпособности (нажмите цифру):";
        if (ability_failed) std::cout << " Способность не сработала.";
        std::cout << '\n';
        ability_failed = false;
        const auto& abilities = game.GetPlayer().GetAbilities();

        if (abilities.empty()) {
            std::cout << "  (нет способностей)\n";
        } else {
            for (const auto& a : abilities) {
                const char* key = "?";
                for (int i = 0; i < 4; ++i) {
                    if (a->GetName() == AbilityName(static_cast<AbilityKind>(i))) { 
                        // (static_cast) int => перечисление AbilityKind
                        key = (i == 0) ? "1" : (i == 1) ? "2" : (i == 2) ? "3" : "4";
                        break;
                    }
                }
                std::cout << "  [" << key << "] " << a->GetName()
                        << " (энергия: " << a->GetEnergyCost() << ")\n";
            }
        }

        std::cout << "\nw/a/s/d - движение, 1..4 - способность, "
                 "i - инвентарь, v - режим отображения, e - закончить ход, q - выход\n";

        std::cout << "\nКоманда: ";
        char command;
        if (!(std::cin >> command) || command == 'q') return 0;
        std::cout << "\n\n";
        if (command == 'e') { game.EndPlayerTurn(); continue; }
        if (command == 'v') { renderer.ToggleMode(); continue; }
        if (command == 'i') {
            const auto& inv = game.GetInventory();
            if (inv.empty()) { std::cout << "Инвентарь пуст.\n"; continue; }
            for (std::size_t i = 0; i < inv.size(); ++i)
                std::cout << i + 1 << " - " << inv[i].GetName() << '\n';
            std::cout << "Использовать (0 — отмена): ";
            int idx;
            if (!(std::cin >> idx)) {
                std::cin.clear(); // очищение ввода (неправильных символов во входном потоке)
                std::cin.ignore(1000, '\n'); // пропуск 1000 неправильных символов(или до конца строки)
                continue;
            }
            if (idx >= 1) game.UseItem(idx - 1); // int => size_t
            continue;
        }
        if (command >= '1' && command <= '4') {        // вычитаем коды символов
            AbilityKind kind = static_cast<AbilityKind>(command - '1'); // int => перечисление AbilityKind
            int x = 0, y = 0;

            if (kind == AbilityKind::kRangedStrike || kind == AbilityKind::kTeleport) {
                std::cout << "Направление (w/a/s/d): ";
                char dir;
                std::cin >> dir;

                int max_steps = 0;
                for (const auto& ability : player.GetAbilities()) {
                    if (ability->GetName() == AbilityName(kind)) {
                        max_steps = ability->GetRange();
                        break;
                    }
                }
                if (max_steps == 0) {
                    std::cout << "Эта способность недоступна.\n";
                    continue;
                }
                std::cout << "Клеток (1-" << max_steps << "): ";
                int steps;
                if (!(std::cin >> steps) || steps < 1 || steps > max_steps) {
                    std::cout << "Неверное количество.\n";
                    std::cin.clear(); // очищение ввода (неправильных символов во входном потоке)
                    std::cin.ignore(1000, '\n'); // пропуск 1000 неправильных символов(или до конца строки)
                    continue;
                }

                int dx = 0, dy = 0;
                switch (dir) {
                    case 'w': dy = -steps; break;
                    case 's': dy =  steps; break;
                    case 'a': dx = -steps; break;
                    case 'd': dx =  steps; break;
                    default: std::cout << "Неверное направление.\n"; continue;
                }
                x = game.GetPlayer().GetX() + dx;
                y = game.GetPlayer().GetY() + dy;
            }

            ability_failed = !player.TryUseAbility(game, kind, x, y);
            continue; // несколько способностей за ход
        }
        switch (command) {
            case 'w': game.Step(Direction::kUp); break;
            case 's': game.Step(Direction::kDown); break;
            case 'a': game.Step(Direction::kLeft); break;
            case 'd': game.Step(Direction::kRight); break;
            default: std::cout << "Неизвестная команда.\n"; break;
        }

        while (lastRank < player.GetRank()) {
            bool hasUpgradable = player.GetAbilities().size() < 4;
            if (!hasUpgradable) {
                for (const auto& ability : player.GetAbilities()) {
                    if (ability->IsUpgradable()) {
                        hasUpgradable = true;
                        break;
                    }
                }
            }

            if (hasUpgradable) {
                AbilityKind kind = renderer.ChooseAbility(player, true);
                if (player.HasAbility(kind)) player.UpgradeAbility(kind);
                else player.AddAbility(kind);
            }
            lastRank++;
        }
    }
    renderer.Render();
}
