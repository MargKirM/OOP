#include "console_renderer.h"

#include <utility>
#include <iostream>

const char* kReset  = "\033[0m";
const char* kRed    = "\033[31m";
const char* kBlue   = "\033[1;94m";
const char* kStatusCell = "\033[30;102m";

ConsoleRenderer::ConsoleRenderer(const Level& level) : level_(level) {}

char ConsoleRenderer::GetCellSymbol(int x, int y) const {

    if (!level_.IsExplored(x, y)) return '?'; // not explored cell

    if (level_.GetPlayerPosition() == std::make_pair(x, y)) {
            return level_.GetPlayer().IsAlive() ? 'P' : 't';
    }

    if(!level_.IsVisible(x, y)) {
        if (level_.GetFactory().Occupies(x, y)) return '@';   // factory is visible
        if (!level_.GetField().IsPassable(x, y)) { // not passable cell
            return '#';
        }
        return '?';
    }

    for(const auto& enemy : level_.GetEnemies()) {
        if (enemy->GetX() == x && enemy->GetY() == y) {
            return enemy->IsAlive() ? 'E' : 'x';
        }
    }

    for (const auto& friend_ : level_.GetFriends()) {
            if (friend_->GetX() == x && friend_->GetY() == y) {
                return 'F';
            }
    }

    if (level_.GetFactory().Occupies(x, y)) return '@';

    if (!level_.GetField().IsPassable(x, y)) { // not passable cell
        return '#';
    }

    int cost = level_.GetField().GetPassCost(x, y);
    if (cost >= 3) return '~'; // swamp
    if (cost == 2) return '^'; // dirt

    return '.'; // usual cell
}

bool ConsoleRenderer::ShouldHighlight(int x, int y) const {
    switch (mode_) {
        case RenderMode::kNormal:
            return false;
        case RenderMode::kHighlightEnemies:
            if (!level_.IsVisible(x, y)) return false;
            for (const auto& e : level_.GetEnemies())
                if (e->IsAlive() && e->GetX() == x && e->GetY() == y) return true;
            return false;
        case RenderMode::kHighlightWalls:
            return level_.IsExplored(x, y) && !level_.GetField().IsPassable(x, y);
        case RenderMode::kHighlightStatusCells:
            return level_.IsExplored(x, y) && level_.GetField().GetCellStatusCount(x, y) > 0;
    }
    return false;
}

void ConsoleRenderer::Render(
    std::size_t number,
    std::optional<std::size_t> total,
    const std::map<std::string, char>& controls,
    bool ability_failed) const 
{
    std::cout << "Уровень " << number;
    if (total) {
        std::cout << " из " << *total;
    }
    std::cout << '\n';

    const GameField& field = level_.GetField();

    for(int y = 0; y < field.GetHeight(); y++) {  
        for(int x = 0; x < field.GetWidth(); x++) {
            char sym = GetCellSymbol(x, y);

            if (ShouldHighlight(x, y)) { //Highlighting
                const char* color = kRed;
                if (mode_ == RenderMode::kHighlightWalls) color = kBlue;
                if (mode_ == RenderMode::kHighlightStatusCells) { //Highlighting cells
                    color = kStatusCell;
                    std::cout << color << sym << ' ' << kReset;
                } else {
                    std::cout << color << sym << kReset << ' ';
                }
            } else {
                std::cout << sym << ' ';
            }
        }
        std::cout << '\n';
    }

    std::cout << "\nP — игрок, E — враг, F — друг, "
                 "@ — фабрика роботов, x — убитый враг, t — убитый игрок, "
                 "# — стена, ? — не исследована, "
                 "~ — болото (3), ^ — грязь (2)\n";

    const Robot& player = level_.GetPlayer();

    std::cout << "\nPlayer: Health " << player.GetHealth() << '/'
                << player.GetMaxHealth()
                << ", Attack " << player.GetAttack()
                << ", Energy " << player.GetEnergy() << '/'
                << player.GetMaxEnergy()
                << ", Experience " << player.GetExperience() << '/'
                << player.GetExperienceToRankUp()
                << ", Rank " << player.GetRank()
                << ", Speed " << player.GetSpeed() << '\n';

    std::cout << "Статусы:";
    if (player.GetStatuses().empty()) {
        std::cout << " (нет)\n";
    } else {
        bool first = true;
        for (const auto& s : player.GetStatuses()) {
            if (!first) std::cout << "        ";
            std::cout << "  " << s->GetDescription() << '\n';
            first = false;
        }
    }
    std::cout << "\nAbilities: ";
    for (const auto& a : player.GetAbilities())
        std::cout << a->GetName() << " (" << a->GetEnergyCost() << ") ";
    std::cout << '\n';

    // only player
    std::cout << "Inventory: ";
    const auto& inv = level_.GetInventory();
    if (inv.empty()) std::cout << "(пусто)";
    else for (const auto& item : inv) std::cout << item.GetName() << "  ";
    std::cout << '\n';

    // Режим отображения
    const char* modeName = "Стандартный";
    switch (mode_) {
        case RenderMode::kNormal:              modeName = "Стандартный"; break;
        case RenderMode::kHighlightEnemies:    modeName = "Подсветка врагов"; break;
        case RenderMode::kHighlightWalls:      modeName = "Подсветка стен"; break;
        case RenderMode::kHighlightStatusCells:modeName = "Подсветка клеток со статусами"; break;
    }
    std::cout << "Режим: " << modeName << '\n';

    if(!player.IsAlive()) {
        std::cout << "Player is dead. Game over!\n";
        return;
    } else if(level_.IsLevelComplete()) {
        std::cout << "Level complete!\n";
        return;
    }


    std::cout << "\nСпособности (нажмите цифру):";

    if (ability_failed)
        std::cout << " Способность не сработала.";

    std::cout << '\n';

    const auto& abilities = player.GetAbilities();

    if (abilities.empty()) {
        std::cout << "  (нет способностей)\n";
    } else {
        for (const auto& a : abilities) {
            char key = '?';

            for (int i = 0; i < 4; ++i) {
                if (a->GetName() ==
                    AbilityName(static_cast<AbilityKind>(i))) {

                    key = controls.at("ability" + std::to_string(i + 1));
                    break;
                }
            }

            std::cout << "  [" << key << "] " << a->GetName()
                      << " (энергия: " << a->GetEnergyCost() << ")\n";
        }
    }
    std::cout << '\n'
              << controls.at("up") << '/'
              << controls.at("left") << '/'
              << controls.at("down") << '/'
              << controls.at("right") << " - движение, "
              << controls.at("ability1") << '/'
              << controls.at("ability2") << '/'
              << controls.at("ability3") << '/'
              << controls.at("ability4") << " - способность, "
              << controls.at("inventory") << " - инвентарь, "
              << controls.at("toggle_mode") << " - режим отображения, "
              << controls.at("end_turn") << " - закончить ход, "
              << controls.at("exit") << " - главное меню\n";

}

void ConsoleRenderer::ToggleMode() { //переключение по кругу
    switch (mode_) {
        case RenderMode::kNormal:               mode_ = RenderMode::kHighlightEnemies; break;
        case RenderMode::kHighlightEnemies:     mode_ = RenderMode::kHighlightWalls; break;
        case RenderMode::kHighlightWalls:       mode_ = RenderMode::kHighlightStatusCells; break;
        case RenderMode::kHighlightStatusCells: mode_ = RenderMode::kNormal; break;
    }
}

void ConsoleRenderer::RenderAbilityChoice(const Robot& robot, bool rank_up) const{
    if (rank_up)
            std::cout << "\nПовышение ранга: выберите способность:\n";
    else
        std::cout << "\nВыберите начальную способность:\n";

    for (int i = 0; i < 4; ++i) { // вывод всех abilities
        AbilityKind kind = static_cast<AbilityKind>(i); // int => перечисление AbilityKind
        std::cout << i + 1 << " - " << AbilityName(kind);
        
        if (rank_up) {
            if (robot.HasAbility(kind)) std::cout << " (улучшить)";
            else std::cout << " (получить)";
        }
        std::cout << '\n';
    }
}
