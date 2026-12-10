#ifndef _COMMAND_H_
#define _COMMAND_H_

#include "level.h"

class ICommand {
public:
    virtual ~ICommand() = default;
    virtual void Execute() = 0;

    virtual bool IsSuccessful() const {
        return true;
    }
};

class MoveCommand : public ICommand {
public:
    MoveCommand(Level& level, Direction direction) : level_(level), direction_(direction) {}

    void Execute() override {
        level_.Step(direction_);
    }

private:
    Level& level_;
    Direction direction_;
};


class EndTurnCommand : public ICommand {
public:
    explicit EndTurnCommand(Level& level) : level_(level) {}

    void Execute() override {
        level_.EndPlayerTurn();
    }

private:
    Level& level_;
};

class UseItemCommand : public ICommand {
public:
    UseItemCommand(Level& level, std::size_t index) : level_(level), index_(index) {}

    void Execute() override {
        level_.UseItem(index_);
    }

private:
    Level& level_;
    std::size_t index_;
};

class AbilityCommand : public ICommand {
public:
    AbilityCommand(Level& level, AbilityKind kind, int x, int y)
        : level_(level), kind_(kind), x_(x), y_(y) {}

    void Execute() override {
        success_ = level_.GetPlayer().TryUseAbility(
            level_, kind_, x_, y_
        );
    }

    bool IsSuccessful() const override {
        return success_;
    }

private:
    Level& level_;
    AbilityKind kind_;
    int x_;
    int y_;
    bool success_ = false;
};

#endif