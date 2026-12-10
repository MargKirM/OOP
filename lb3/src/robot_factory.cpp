#include "robot_factory.h"

#include <algorithm>

namespace {
    constexpr int kMinPeriod = 8;
}

RobotFactory::RobotFactory(int x, int y, int period, int level) :
    level_(level),
    x_(x), 
    y_(y), 
    period_(period < kMinPeriod ? kMinPeriod : period),
    counter_(0)
{}

int RobotFactory::GetX() const {
    return x_;
}
int RobotFactory::GetY() const {
    return y_;
}
int RobotFactory::GetPeriod() const {
    return period_;
}
int RobotFactory::GetCounter() const {
    return counter_;
}

bool RobotFactory::CanMakeRobot() {
    ++counter_;
    if(counter_ >= period_) {
        counter_ = 0;
        return true;
    }
    return false;
}

bool RobotFactory::Occupies(int x, int y) const {
    return (x == x_ || x == x_ + 1) &&
            (y == y_ || y == y_ + 1);
}

void RobotFactory::ResetCounter() {
    counter_ = period_ - 1; // to try next turn
}

std::unique_ptr<Robot> RobotFactory::GenerateEnemy(int placed) {
    auto robot = std::make_unique<Robot>("Enemy" + std::to_string(placed), 
        40 + level_,
        40 + level_,
        5 + level_,
        30 + level_,
        30 + level_,
        0,
        100,
        3 + level_,
        1 + level_);

    robot->AddAbility((std::rand() % 2) ? AbilityKind::kHeal : AbilityKind::kTeleport); // Heal or Teleport for enemy
    
    int rankIncrease = std::clamp(level_, 0, 9);
    robot->AddExperience(rankIncrease * robot->GetExperienceToRankUp());
    
    return robot;
}

std::unique_ptr<Robot> RobotFactory::GenerateFriend(int placed) {
    auto robot = std::make_unique<Robot>("Friend" + std::to_string(placed),
        40 + level_,
        40 + level_,
        0,
        20 + level_,
        20 + level_,
        0,
        100,
        1 + level_,
        1 + level_);
    return robot;
}