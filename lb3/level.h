#ifndef _LEVEL_H_
#define _LEVEL_H_

#include <memory>
#include <utility>
#include <vector>

#include "ability.h"
#include "direction.h"
#include "game_field.h"
#include "item.h"
#include "robot.h"
#include "robot_factory.h"
#include "status.h"
class Level {
public:
    Level(Robot& player,
          std::unique_ptr<GameField> field,
          std::unique_ptr<RobotFactory> factory,
          std::vector<std::unique_ptr<Robot>> enemies,
          std::vector<std::unique_ptr<Robot>> friends
        ); // constructor

    Level(const Level&) = delete; // copy constructor is forbidden (unique_ptr)
    Level& operator=(const Level&) = delete; // copy operator is forbidden

    Level(Level&&) = delete; // move constructor is forbidden
    Level& operator=(Level&&) = delete; // move operator is forbidden

    ~Level() = default; // destructor

    void Configure(AbilityKind start_ability = AbilityKind::kAreaStrike);
    void Step(Direction direction);
    bool IsLevelComplete() const;
    void EndPlayerTurn();

    const GameField& GetField() const {
        return *field_;
    }

    const std::vector<std::unique_ptr<Robot>>& GetEnemies() const {
        return enemies_;
    }

    const std::vector<std::unique_ptr<Robot>>& GetFriends() const {
        return friends_;
    }

    RobotFactory& GetFactory() const {
        return *robotFactory_;
    }

    bool IsFriend(const Robot& robot) const;
    bool IsVisible(int x, int y) const;
    bool IsExplored(int x, int y) const;

    Robot& GetPlayer() const {
        return player_;
    }

    std::pair<int, int> GetPlayerPosition() const {
        return { player_.GetX(), player_.GetY() };
    }

    // for abilities
    std::vector<Robot*> GetRobots() const;
    bool TeleportRobot(Robot& robot, int x, int y);

    bool IsOccupiedExcept(int x, int y, const Robot* except) const;

    // for player
    bool PlayerUseAbility(AbilityKind kind, int tx, int ty);

    // only player
    const std::vector<Item>& GetInventory() const { return inventory_; }
    void AddItem(ItemKind kind);
    bool UseItem(std::size_t index);

private:
    void StepPlayer(Direction direction);
    void StepEnemies();
    void StepFriends();
    void RegenerateEnergy();
    void ApplyInteraction(Robot& robot, int x, int y);

    bool TryAttack(Robot& attacker, int x, int y);
    bool TryMoveRobot(Robot& robot, int x, int y);
    bool TryMovePlayer(int x, int y);
    bool TryMoveEnemy(Robot& enemy, int x, int y);
    bool TryMoveFriend(Robot& friendRobot, int x, int y);
    void UpdateVisibility();

    bool IsEnemyAt(int x, int y) const;

    void GenerateEnemyFromFactory();

    void GenerateCellStatuses();
    std::unique_ptr<IStatus> RandomStatus();
    ItemKind RandomItemKind();

    Robot& player_;
    std::unique_ptr<GameField> field_;
    std::unique_ptr<RobotFactory> robotFactory_;
    std::vector<std::unique_ptr<Robot>> enemies_;
    std::vector<std::unique_ptr<Robot>> friends_;
    
    std::vector<std::vector<bool>> explored_cells_;
    std::vector<Item> inventory_;   // player
};

#endif
