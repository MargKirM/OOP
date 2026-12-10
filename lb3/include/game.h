#ifndef _GAME_H_
#define _GAME_H_

#include "level_generator.h"
#include "game_field.h"

#include <type_traits>
#include <optional>
#include <stdexcept>
#include <memory>
#include <utility>


enum class GameStatus {
    kReady, // game made but not started
    kRunning, // playing now
    kLevelComplete, // current completed
    kVictory, // all levels completed (impossible for infinity game)
    kDefeat // проигрыш
};

// интерфейс Game
class IGame { // RandomLevelGenerator, FileLevelGenerator, IndefiniteLevelGenerator - разные типы
public:
    virtual ~IGame() = default;

    virtual Robot&  getPlayer() = 0;
    virtual Level*  getCurrentLevel() = 0; // (не ссылка)до начала игры текущ. уровня может не существ. (null)
    virtual Level*  nextLevel() = 0;

    virtual GameStatus getStatus() const = 0;
    virtual std::size_t getLevelNumber() const = 0;

    virtual std::optional<std::size_t>getTotalLevels() const = 0; // for infinity

    // virtual bool    isFinished() = 0;
    bool isFinished() const {
        const auto status = getStatus();

        return status == GameStatus::kVictory || status == GameStatus::kDefeat;
    }
};

template <typename T>
class Game : public IGame {
    static_assert(std::is_base_of_v<LevelGenerator, T>, "T must derive from LevelGenerator");

public:
    Game(T& levelGenerator): levelGenerator_(levelGenerator),
                             player_(levelGenerator.CreatePlayer()) {}

    ~Game() override = default;

    Robot&  getPlayer() override {return *player_;}
    Level*  getCurrentLevel() override {
        return currentLevel_.get();
    }

    GameStatus getStatus() const override {
        if (!player_->IsAlive()) {
            return GameStatus::kDefeat;
        }

        if (!currentLevel_) {
            return GameStatus::kReady;
        }

        if (!currentLevel_->IsLevelComplete()) {
            return GameStatus::kRunning;
        }

        const auto total = getTotalLevels();

        if (total && levelNumber_ >= *total) {
            return GameStatus::kVictory;
        }

        return GameStatus::kLevelComplete;
    }
    
    std::size_t getLevelNumber() const override {
        return levelNumber_;
    }

    std::optional<std::size_t> getTotalLevels() const override {
        return levelGenerator_.GetTotalLevels();
    }
    
    Level* nextLevel() override {
        const auto status = getStatus();
        if (status != GameStatus::kReady && status != GameStatus::kLevelComplete) {
            return nullptr;
        }
        auto next = levelGenerator_.GenerateNextLevel(getPlayer());
        
        if (!next) {
            throw std::runtime_error("Level generation failed");
        }
        if (status == GameStatus::kLevelComplete) {
            player_->ClearStatuses();
            player_->SetEnergy(player_->GetMaxEnergy());
        }
        currentLevel_ = std::move(next);

        levelNumber_++;
        return currentLevel_.get();
    }

    template<typename Input, typename Renderer>
    void Run(Input& input) {
        auto& player = getPlayer();

        for (auto level = nextLevel(); level && !isFinished(); level = nextLevel()) {

            Renderer renderer(*level);

            if (getLevelNumber() == 1) { // start(first level) ability choosing
                auto ability = input.ChooseAbility(player, false, renderer);
                player.AddAbility(ability);
            }

            bool ability_failed = false;

            for (int lastRank = player.GetRank();
                player.IsAlive() && !level->IsLevelComplete();) {

                renderer.Render(
                    getLevelNumber(),
                    getTotalLevels(),
                    input.GetControls(),
                    ability_failed
                );

                ability_failed = false;

                // reading command
                char command = input.ReadKey();

                if (input.IsExit(command)) return;

                if (input.IsToggleMode(command)) {
                    renderer.ToggleMode();
                    continue;
                }

                auto cmd = input.ReadCommand(*level, command);

                if (cmd) {
                    cmd->Execute();
                    ability_failed = !cmd->IsSuccessful();
                }

                while (lastRank < player.GetRank()) {
                    bool hasUpgradable =
                        player.GetAbilities().size() < 4;

                    if (!hasUpgradable) {
                        for (const auto& ability : player.GetAbilities()) {
                            if (ability->IsUpgradable()) {
                                hasUpgradable = true;
                                break;
                            }
                        }
                    }

                    if (hasUpgradable) {
                        AbilityKind kind =
                            input.ChooseAbility(player, true, renderer);

                        if (player.HasAbility(kind))
                            player.UpgradeAbility(kind);
                        else
                            player.AddAbility(kind);
                    }

                    lastRank++;
                }
            }

            renderer.Render(
                getLevelNumber(), 
                getTotalLevels(), 
                input.GetControls()
            );
        }
    }

private:
    T& levelGenerator_;
    // std::unique_ptr<T> levelGenerator_;
    std::unique_ptr<Robot> player_;
    std::unique_ptr<Level> currentLevel_;

    std::size_t levelNumber_ = 0;
};


#endif // _GAME_H_
