#include "level.h"

#include <cstdlib>
#include <utility>

constexpr int kEnergyRegen = 10;
constexpr int kMoveEnergyCost = 1;
constexpr int kAttackEnergyCost = 2;

// чем больше статусов, тем меньше вероятность

// inventory
constexpr int kItemHeal = 30;
constexpr int kItemEnergyRegen = 20;
constexpr int kItemAttackBonus = 5;
constexpr int kAttackBoostTurns = 1;

Level::Level(Robot& player,
             std::unique_ptr<GameField> field,
             std::unique_ptr<RobotFactory> factory,
             std::vector<std::unique_ptr<Robot>> enemies,
             std::vector<std::unique_ptr<Robot>> friends) 
: player_(player),
  field_(std::move(field)),
  robotFactory_(std::move(factory)),
  enemies_(std::move(enemies)),
  friends_(std::move(friends))
{
    explored_cells_.assign(field_->GetHeight(), std::vector<bool>(field_->GetWidth(), false));
    UpdateVisibility();
}

bool Level::IsOccupiedExcept(int x, int y, const Robot* except) const {
    if (&player_ != except && player_.GetX() == x && player_.GetY() == y) {
        return true;
    }

    for (const auto& enemy : enemies_) {
        if (enemy.get() == except) continue;
        if (!enemy->IsAlive()) continue;
        if (enemy->GetX() == x && enemy->GetY() == y) return true;
    }

    for (const auto& friend_ : friends_) {
        if (friend_.get() == except) continue;
        if (friend_->GetX() == x && friend_->GetY() == y) return true;
    }

    return false;
}

bool Level::IsEnemyAt(int x, int y) const {
    for (const auto& enemy : enemies_) {
        if (!enemy->IsAlive()) continue;
        if (enemy->GetX() == x && enemy->GetY() == y) return true;
    }
    return false;
}

bool Level::IsFriend(const Robot& robot) const {
    for (const auto& f : friends_) {
        if (f.get() == &robot) return true; // is friend
    }
    return false;
}

void Level::ApplyInteraction(Robot& robot, int x, int y) {
    // friend
    if (IsFriend(robot)) {
        if (player_.GetX() == x && player_.GetY() == y) {
            robot.Interact(player_, false); // heal
        }
        return;
    }

    // player attacks
    if (&robot == &player_) {
        for (const auto& enemy : enemies_) {
            if (!enemy->IsAlive()) continue;
            if (enemy->GetX() == x && enemy->GetY() == y) {
                robot.Interact(*enemy, true);
                return;
            }
        }
        return; // player doesn't attack friend
    }

    // enemy attacks only player
    if (player_.GetX() == x && player_.GetY() == y) {
        robot.Interact(player_, true);
    }
}

bool Level::IsVisible(int x, int y) const {
    if (!field_->IsInside(x, y)) return false;

    int r = player_.GetVisibilityRadius();
    int dx = std::abs(x - player_.GetX());
    int dy = std::abs(y - player_.GetY());

    return dx <= r && dy <= r;
}

bool Level::IsExplored(int x, int y) const {
    if (!field_->IsInside(x, y)) return false;
    return explored_cells_[y][x];
}

void Level::UpdateVisibility() {
    int r = player_.GetVisibilityRadius();
    int px = player_.GetX();
    int py = player_.GetY();

    for (int y = py - r; y <= py + r; y++) {
        for (int x = px - r; x <= px + r; x++) {
            if (field_->IsInside(x, y)) {
                explored_cells_[y][x] = true;
            }
        }
    }
}

bool Level::TryMoveRobot(Robot& robot, int x, int y) {
    if (!field_->IsPassable(x, y)) return false;
    if (IsOccupiedExcept(x, y, &robot)) return false;
    if (robot.GetEnergy() < kMoveEnergyCost) return false;
    if (robot.IsMovementBlocked()) return false;   // slow

    robot.SetEnergy(robot.GetEnergy() - kMoveEnergyCost);
    robot.SetPosition(x, y);
    field_->GetCell(x, y)->ApplyRandomStatusTo(robot);
    return true;
}

bool Level::TryAttack(Robot& attacker, int x, int y) {
    if (attacker.GetEnergy() < kAttackEnergyCost) return false;
    attacker.SetEnergy(attacker.GetEnergy() - kAttackEnergyCost);
    ApplyInteraction(attacker, x, y);
    return false; // end of turn
}

bool Level::TryMovePlayer(int x, int y) {
    if (IsEnemyAt(x, y)) { // enemy
        return TryAttack(player_, x, y);
    }
    return TryMoveRobot(player_, x, y);
}

bool Level::TryMoveEnemy(Robot& enemy, int x, int y) {
    if (player_.GetX() == x && player_.GetY() == y) {
        if(!player_.IsAlive()) return false;
        return TryAttack(enemy, x, y);
    }
    return TryMoveRobot(enemy, x, y);
}

bool Level::TryMoveFriend(Robot& friendRobot, int x, int y) {
    if (player_.GetX() == x && player_.GetY() == y) return false;

    return TryMoveRobot(friendRobot, x, y);
}

void Level::StepPlayer(Direction direction) {
    if (!player_.IsAlive()) return;

    int budget = player_.GetSpeed();

    while(budget > 0) {
        int x = player_.GetX();
        int y = player_.GetY();

        switch (direction) {
            case Direction::kUp:    --y; break;
            case Direction::kDown:  ++y; break;
            case Direction::kLeft:  --x; break;
            case Direction::kRight: ++x; break;
        }

        int cost = field_->GetPassCost(x, y);
        if (cost > budget) break;

        if(!TryMovePlayer(x, y)) break;

        budget -= cost;
    }
}

void Level::StepEnemies() {
    if (!player_.IsAlive()) return;

    for (auto& enemy : enemies_) {
        if (!enemy->IsAlive()) continue;

        int budget = enemy->GetSpeed();
        int playerX = player_.GetX();
        int playerY = player_.GetY(); 

        while(budget > 0) {
            int x = enemy->GetX();
            int y = enemy->GetY();
            int dx = playerX - x;
            int dy = playerY - y;

            if (std::abs(dx) > std::abs(dy)) {
                x += (dx > 0) ? 1 : -1;
            } else if (dy != 0) {
                y += (dy > 0) ? 1 : -1;
            } else break;

            int cost = field_->GetPassCost(x, y);
            if (cost > budget) break;

            if (!TryMoveEnemy(*enemy, x, y)) break;

            budget -= cost;
        }
    }
}

void Level::StepFriends() {
    for (auto& friendRobot : friends_) {
        if (!friendRobot->IsAlive()) continue;

        int budget = friendRobot->GetSpeed();
        int playerX = player_.GetX();
        int playerY = player_.GetY(); 

        while (budget > 0) {
            int x = friendRobot->GetX();
            int y = friendRobot->GetY();

            int dx = playerX - x;
            int dy = playerY - y;

            if (std::abs(dx) + std::abs(dy) == 1) { // heals player
                friendRobot->Interact(player_, false);
                break;
            }

            if (std::abs(dx) > std::abs(dy)) {
                x += (dx > 0) ? 1 : -1;
            } else if (dy != 0) {
                y += (dy > 0) ? 1 : -1;
            } else break;

            int cost = field_->GetPassCost(x, y);
            if (cost > budget) break;

            if (!TryMoveFriend(*friendRobot, x, y)) break;
            budget -= cost;
        }
    }
}

void Level::RegenerateEnergy() {
    if(player_.IsAlive()) {
        player_.RegenerateEnergy(kEnergyRegen);
    }

    for (auto& enemy : enemies_) {
        if(enemy->IsAlive()) enemy->RegenerateEnergy(kEnergyRegen);
    }

    for (auto& friend_ : friends_) {
        friend_->RegenerateEnergy(kEnergyRegen);
    }
}

void Level::EndPlayerTurn() {
    StepEnemies();
    StepFriends();
    if (!IsLevelComplete()) GenerateEnemyFromFactory();
    RegenerateEnergy();

    if (player_.HasStatus("Получение предмета")) {  // ItemPickup only for player
        AddItem(RandomItemKind());
    }
    // check status at the end of turn
    player_.EndTurn();
    for (auto& e : enemies_) if (e->IsAlive()) e->EndTurn();
    for (auto& f : friends_) f->EndTurn();

    UpdateVisibility();
}

void Level::Step(Direction direction) { //can we continue game  ???
    if (!player_.IsAlive() || IsLevelComplete()) return;
    StepPlayer(direction);
    EndPlayerTurn();
}

bool Level::IsLevelComplete() const {
    for (const auto& enemy : enemies_) {
        if (enemy->IsAlive()) return false;
    }
    return true;
}

void Level::GenerateEnemyFromFactory() {
    if (robotFactory_ && robotFactory_->CanMakeRobot()) {
        int fx = robotFactory_->GetX();
        int fy = robotFactory_->GetY();
    
        for (int dy = -1; dy <= 2; dy++) { //go around factory
            for (int dx = -1; dx <= 2; dx++) {
                int x = fx + dx;
                int y = fy + dy;
    
                if (!field_->IsInside(x, y)) continue;
                if (robotFactory_->Occupies(x, y)) continue;
                if (!field_->IsPassable(x, y)) continue; // walls
                if (IsOccupiedExcept(x, y, nullptr)) continue; //anyone is excepted
    
                auto new_enemy = robotFactory_->GenerateEnemy(enemies_.size());
                new_enemy->SetPosition(x, y);
                enemies_.push_back(std::move(new_enemy));
                return;
            }
        }
        robotFactory_->ResetCounter(); // place for generating is not found
    }
}

std::vector<Robot*> Level::GetRobots() const { // for abilities
    std::vector<Robot*> robots;
    if (player_.IsAlive()) robots.push_back(&player_);
    for (const auto& e : enemies_) if (e->IsAlive()) robots.push_back(e.get());
    for (const auto& f : friends_) if (f->IsAlive()) robots.push_back(f.get());
    return robots;
}

bool Level::TeleportRobot(Robot& robot, int x, int y) {
    if (!field_->IsPassable(x, y)) return false;
    if (IsOccupiedExcept(x, y, &robot)) return false;
    robot.SetPosition(x, y);
    field_->GetCell(x, y)->ApplyRandomStatusTo(robot);
    if (&robot == &player_) UpdateVisibility();
    return true;
}

void Level::AddItem(ItemKind kind) { // добавить предмет (inventory)
    inventory_.push_back(Item(kind));
}

bool Level::UseItem(std::size_t index) {
    if (index >= inventory_.size()) return false;
    ItemKind kind = inventory_[index].GetKind();
    switch (kind) {
        case ItemKind::kHealthPotion:
            player_.Heal(kItemHeal);
            break;
        case ItemKind::kEnergyPotion:
            player_.RegenerateEnergy(kItemEnergyRegen);
            break;
        case ItemKind::kAttackBoost:
            player_.AddStatus(CreateAttackBoostStatus(kItemAttackBonus, kAttackBoostTurns));
            break;
    }
    inventory_.erase(inventory_.begin() + index);
    return true;
}

ItemKind Level::RandomItemKind() {  // предметы = inventory = инвентарь
    switch (std::rand() % 3) {
        case 0: return ItemKind::kHealthPotion;
        case 1: return ItemKind::kEnergyPotion;
        default: return ItemKind::kAttackBoost;     // ~33% — предмет
    }
}
