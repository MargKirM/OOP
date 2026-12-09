#ifndef LAB1_ROBOT_FACTORY_H_
#define LAB1_ROBOT_FACTORY_H_

#include "robot.h"
#include <functional>

class RobotFactory {
public:
    RobotFactory(int x, int y, int period, int level);

    int GetX() const; // upper left corner
    int GetY() const; // upper left corner
    int GetPeriod() const; // how many turns between creates
    int GetCounter() const; // count of passed turns

    bool CanMakeRobot();

    bool Occupies(int x, int y) const;

    void ResetCounter();

    std::unique_ptr<Robot> GenerateEnemy(int placed);
    std::unique_ptr<Robot> GenerateFriend(int placed);

private:
    int level_;
    int x_;
    int y_;
    int period_;
    int counter_;
};

#endif