#ifndef _GAME_H_
#define _GAME_H_

#include "level_generator.h"
#include "game_field.h"

class IGame {
public:
    virtual ~IGame() = 0;

    virtual Robot&  getPlayer() = 0;
    virtual Level*  nextLevel() = 0;
    virtual bool    isFinished() = 0;
};

template <typename T>
class Game : public IGame {
    static_assert(std::is_base_of_v<LevelGenerator, T>, "T must derive from LevelGenerator");

public:
    Game(T& levelGenerator): levelGenerator_(levelGenerator),
                             player_(levelGenerator.CreatePlayer()) {}

    ~Game() override = default;

    Robot&     getPlayer() override { return *player_; }
    Level*     nextLevel() override {
        currentLevel_ = levelGenerator_.GenerateNextLevel(getPlayer());
        return currentLevel_.get();
    }

    bool isFinished() override {
        return !player_->IsAlive() || !currentLevel_ || currentLevel_->IsLevelComplete();
    }

private:
    T& levelGenerator_;
    std::unique_ptr<Robot> player_;
    std::unique_ptr<Level> currentLevel_;
};


#endif // _GAME_H_
