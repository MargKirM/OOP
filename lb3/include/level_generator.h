#ifndef _LEVEL_GENERATOR_H_
#define _LEVEL_GENERATOR_H_

#include "level.h"
#include "status.h"
#include "json.hpp"

#include <cstdint>
#include <cstdlib>
#include <functional>
#include <optional>
#include <algorithm>

using RobotGenerator = std::function<std::unique_ptr<Robot>(int)>;
using CrossOccupationDetector = std::function<bool(int, int)>;

constexpr int kChanceTwoStatuses = 10;   // 10% — two
constexpr int kChanceOneStatus   = 15;   // 15% — one (at all 25%)
constexpr int kBurningCellTurns  = 3;
constexpr int kBurningCellDamage = 4;
constexpr int kShieldCellAmount  = 15;

constexpr int kBaseWallCount = 6;
constexpr int kBaseSwampCount = 5;
constexpr int kBaseDirtCount = 3;

constexpr int kWallsPerLevel = 2;
constexpr int kSwampsPerLevel = 1;
constexpr int kDirtPerLevel = 1;

constexpr int kMaxTerrainDifficulty = 10; // сложность рельефа (field size = const)

constexpr int kMaxRobotDifficulty = 100;

class LevelGenerator {
public:
    virtual ~LevelGenerator() = default;

    std::unique_ptr<Robot> CreatePlayer() { return std::make_unique<Robot>("Player", 100, 100, 10, 40, 50, 0, 100, 3, 2); }

    virtual std::unique_ptr<Level> GenerateNextLevel(Robot& player) = 0;

    virtual std::optional<std::size_t>GetTotalLevels() const = 0;
protected:
    bool IsOccupied(const std::vector<std::unique_ptr<Robot>>& robots, int x, int y) {
        for (const auto& robot : robots) {
            if (robot->GetX() == x && robot->GetY() == y) return true;
        }
        return false;
    }
};

template<int32_t N>
class RandomLevelGenerator : public LevelGenerator {
    // static_assert(N > 0, "Level count must be positive");
public:
    RandomLevelGenerator() = default;
    virtual ~RandomLevelGenerator() = default;

    // No copy, no move. Just work with instance reference or pointer
    RandomLevelGenerator(const RandomLevelGenerator&) = delete;
    RandomLevelGenerator& operator=(const RandomLevelGenerator&) = delete;
    RandomLevelGenerator(RandomLevelGenerator&&) = delete;
    RandomLevelGenerator& operator=(RandomLevelGenerator&&) = delete;

    std::unique_ptr<Level> GenerateNextLevel(Robot& player) override {
        if (INT32_MAX == N || generatedLevel_ < N) {
            player.SetPosition(0, 0); 
            
            auto field = std::make_unique<GameField>(15, 15);

            int fx = field->GetWidth() / 2 - 1; // place of factory
            int fy = field->GetHeight() / 2 - 1;

            for(int dy = 0; dy < 2; dy++) {
                for(int dx = 0; dx < 2; dx++) {
                    field->SetPassable(fx + dx, fy + dy, false);
                }
            }

            // Terrain difficulty
            const int difficulty = std::min(generatedLevel_, kMaxTerrainDifficulty);

            GenerateTerrain( // walls
                field.get(),
                kBaseWallCount + difficulty * kWallsPerLevel,
                0
            );

            GenerateTerrain( // swamp (cost == 3)
                field.get(),
                kBaseSwampCount + difficulty * kSwampsPerLevel,
                3
            );

            GenerateTerrain( // dirt (cost == 2)
                field.get(),
                kBaseDirtCount + difficulty * kDirtPerLevel,
                2
            );

            GenerateCellStatuses(field.get());

            auto factory = std::make_unique<RobotFactory>(fx, fy, 5, 
                                                          std::min(generatedLevel_, kMaxRobotDifficulty));
            auto enemies = Generate(player, field.get(), 3, [&factory](int placed) { 
                return factory->GenerateEnemy(placed);
            }, 
            [](int, int) { 
                return false; 
            });

            auto friends = Generate(player, field.get(), 1, [&factory](int placed) {
                return factory->GenerateFriend(placed);
            },
            [&](int x, int y) { 
                return IsOccupied(enemies, x, y);
            });

            
            auto level = std::make_unique<Level>(player,
                std::move(field),
                std::move(factory),
                std::move(enemies),
                std::move(friends));

            if (generatedLevel_ < INT32_MAX) generatedLevel_++;

            return level;

            } else {
            return nullptr;
        }
    }

    std::optional<std::size_t> GetTotalLevels() const override {
        if constexpr (N == INT32_MAX) {
            return std::nullopt;
        } else {
            return static_cast<std::size_t>(N);
        }
    }

private:
    int generatedLevel_{0};

    std::vector<std::unique_ptr<Robot>> Generate(
        Robot& player,
        GameField* field,
        int count,
        RobotGenerator rg,
        CrossOccupationDetector cod)
    {
        std::vector<std::unique_ptr<Robot>> result;

        int placed = 0;
        for (int y = 0; y < field->GetHeight() && placed < count; y++) {
            for (int x = 0; x < field->GetWidth() && placed < count; x++) {
                if (!field->IsPassable(x, y)) continue;
                if (player.GetX() == x && player.GetY() == y) continue;
                if (IsOccupied(result, x, y) || cod(x, y)) continue;

                auto robot = rg(placed);
                robot->SetPosition(x, y);
                result.push_back(std::move(robot));
                placed++;
            }
        }
        return result;
    }

    // statuses
    void GenerateCellStatuses(GameField* field) {
        // увелич. вероятность появления статусов
        const int difficulty = std::min(generatedLevel_, 10);
        const int chanceTwo = kChanceTwoStatuses + difficulty * 2;
        const int chanceOne = kChanceOneStatus + difficulty * 3;

        for (int y = 0; y < field->GetHeight(); y++) {
            for (int x = 0; x < field->GetWidth(); x++) {
                if (!field->IsPassable(x, y)) continue;
                int roll = std::rand() % 100;
                if (roll < chanceTwo) {
                    // изначальная вероятность:
                    // 10% — два статуса
                    field->AddStatusToCell(x, y, RandomStatus());
                    field->AddStatusToCell(x, y, RandomStatus());
                } else if (roll < chanceTwo + chanceOne) {
                    // 15% — один статус
                    field->AddStatusToCell(x, y, RandomStatus());
                }
                // остальные 75% — без статусов
            }
        }
    }

    std::unique_ptr<IStatus> RandomStatus() {
        switch (std::rand() % 5) {
            case 0: return CreateSlowStatus();
            case 1: return CreateOverloadStatus();
            case 2: return CreateBurningStatus(kBurningCellTurns, kBurningCellDamage);
            case 3: return CreateShieldStatus(kShieldCellAmount);
            default: return CreateItemPickupStatus();   // 20% — предмет (всего 5 шт. => 5*20=100)
        }
    }

    void GenerateTerrain(GameField* field, int count, int cost) {
        int placed = 0;
        int attempts = 0;

        const int maxAttempts = field->GetWidth() * field->GetHeight() * 2;

        while (placed < count && attempts < maxAttempts) {
            attempts++;

            int x = std::rand() % field->GetWidth();
            int y = std::rand() % field->GetHeight();

            if (x == 0 && y == 0) continue;
            if (cost == 0 && (x == 0 || y == 0)) continue;
            if (!field->IsPassable(x, y)) continue;
            if (field->GetPassCost(x, y) != 1) continue; // уже есть грязь/болото/стена

            if (cost == 0) { // wall
                field->SetPassable(x, y, false);
            } else field->SetPassCost(x, y, cost);

            placed++;
        }
    }
};

class FileLevelGenerator : public LevelGenerator {
public:
    FileLevelGenerator(const std::string& fileName);
    virtual ~FileLevelGenerator() = default;

    // No copy, no move. Just work with instance reference or pointer
    FileLevelGenerator(const FileLevelGenerator&) = delete;
    FileLevelGenerator& operator=(const FileLevelGenerator&) = delete;
    FileLevelGenerator(FileLevelGenerator&&) = delete;
    FileLevelGenerator& operator=(FileLevelGenerator&&) = delete;

    std::unique_ptr<Level> GenerateNextLevel(Robot& player) override;

    std::optional<std::size_t> GetTotalLevels() const override;
private:
    const std::string fileName_;
    nlohmann::json levels_;
    int generatedLevel_{0};

    void LoadTerrain(GameField* field, const nlohmann::json& positions, int cost);
    
    std::vector<std::unique_ptr<Robot>> LoadRobots(
        GameField* field,
        const nlohmann::json& positions,
        int px, int py,
        RobotGenerator rg,
        CrossOccupationDetector cod);

    std::unique_ptr<IStatus> LoadStatus(const nlohmann::json& data);

};

using IndefiniteLevelGenerator = RandomLevelGenerator<INT32_MAX>;

#endif // _LEVEL_GENERATOR_H_