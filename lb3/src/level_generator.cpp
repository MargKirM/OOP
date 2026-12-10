#include "level_generator.h"
#include "json.hpp"

#include <fstream>
#include <stdexcept>

using json = nlohmann::json;

FileLevelGenerator::FileLevelGenerator(const std::string& fileName)
    : fileName_(fileName)
{
    std::ifstream file(fileName_);

    if (!file.is_open()) {
        throw std::runtime_error(
            "Cannot open file: " + fileName_
        );
    }

    json data = json::parse(file); // преобразование содерж. файла в JSON-объект

    levels_ = data.at("levels"); // levels array

    if (!levels_.is_array() || levels_.empty()) {
        throw std::runtime_error("Invalid levels");
    }
}

std::optional<std::size_t> FileLevelGenerator::GetTotalLevels() const {
    return levels_.size(); // кол-во уровней
}

void FileLevelGenerator::LoadTerrain(GameField* field, const json& positions, int cost) {
    if (!positions.is_array()) {
        throw std::runtime_error("Invalid terrain");
    }

    for (const auto& position : positions) {
        if (!position.is_array() || position.size() != 2) {
            throw std::runtime_error("Invalid position");
        }

        int x = position.at(0).get<int>();
        int y = position.at(1).get<int>();

        if (!field->IsPassable(x, y) ||
            field->GetPassCost(x, y) != 1) {
            throw std::runtime_error("Terrain overlap");
        }

        if (cost == 0) {
            field->SetPassable(x, y, false);
        } else {
            field->SetPassCost(x, y, cost);
        }
    }
}

std::vector<std::unique_ptr<Robot>> FileLevelGenerator::LoadRobots(
    GameField* field,
    const json& positions,
    int px, int py,
    RobotGenerator rg,
    CrossOccupationDetector cod)
{
    if (!positions.is_array()) {
        throw std::runtime_error("Invalid robots");
    }

    std::vector<std::unique_ptr<Robot>> result;

    int placed = 0;

    for (const auto& position : positions) {
        if (!position.is_array() || position.size() != 2) {
            throw std::runtime_error("Invalid robot position");
        }

        int x = position.at(0).get<int>();
        int y = position.at(1).get<int>();

        if (!field->IsPassable(x, y)) {
            throw std::runtime_error("Invalid robot position");
        }

        if (x == px && y == py) {
            throw std::runtime_error("Player overlap");
        }

        if (IsOccupied(result, x, y) || cod(x, y)) {
            throw std::runtime_error("Robot overlap");
        }

        auto robot = rg(placed);

        robot->SetPosition(x, y);
        result.push_back(std::move(robot));

        placed++;
    }

    return result;
}

std::unique_ptr<IStatus> FileLevelGenerator::LoadStatus(const json& data) {
    std::string type = data.at("type").get<std::string>();

    if (type == "slow") {
        return CreateSlowStatus();
    }

    if (type == "overload") {
        return CreateOverloadStatus();
    }

    if (type == "burning") {
        int turns = data.at("turns").get<int>();
        int damage = data.at("damage").get<int>();

        if (turns <= 0 || damage <= 0) {
            throw std::runtime_error("Invalid burning status");
        }
        return CreateBurningStatus(turns, damage);
    }

    if (type == "shield") {
        int amount = data.at("amount").get<int>();

        if (amount <= 0) {
            throw std::runtime_error("Invalid shield");
        }
        return CreateShieldStatus(amount);
    }

    if (type == "item") {
        return CreateItemPickupStatus();
    }

    throw std::runtime_error("Unknown status");
}


std::unique_ptr<Level>FileLevelGenerator::GenerateNextLevel(Robot& player) {
    if (static_cast<std::size_t>(generatedLevel_) >= levels_.size()) {
        return nullptr;
    }
    // no copy json object
    const auto& data = levels_.at(generatedLevel_); // описание конкретного уровня
    
    int width = data.at("width").get<int>();
    int height = data.at("height").get<int>();

    if (width < 5 || width > 50 || height < 5 || height > 50) {
        throw std::runtime_error("Invalid field size");
    }

    auto field = std::make_unique<GameField>(width, height);

    LoadTerrain(field.get(), data.at("walls"), 0);
    LoadTerrain(field.get(), data.at("swamps"), 3);
    LoadTerrain(field.get(), data.at("dirt"), 2);


    const auto& factoryData = data.at("factory");

    int fx = factoryData.at("x").get<int>();
    int fy = factoryData.at("y").get<int>();
    int period = factoryData.at("period").get<int>();

    if (fx < 0 || fy < 0 || fx >= width - 1 || fy >= height - 1 || period < 8) {
        throw std::runtime_error("Invalid factory");
    }

    for (int dy = 0; dy < 2; dy++) {
        for (int dx = 0; dx < 2; dx++) {
            if (!field->IsPassable(fx + dx, fy + dy) ||
                field->GetPassCost(fx + dx, fy + dy) != 1) {
                throw std::runtime_error("Factory overlap");
            }

            field->SetPassable(fx + dx, fy + dy, false);
        }
    }

    auto factory = std::make_unique<RobotFactory>( // factory object
        fx, fy, period,
        std::min(generatedLevel_, kMaxRobotDifficulty)
    );


    const auto& playerData = data.at("player");

    int px = playerData.at("x").get<int>();
    int py = playerData.at("y").get<int>();

    if (!field->IsPassable(px, py)) {
        throw std::runtime_error("Invalid player position");
    }

    auto enemies = LoadRobots(
        field.get(),
        data.at("enemies"),
        px, py,
        [&factory](int placed) {
            return factory->GenerateEnemy(placed);
        },
        [](int, int) {
            return false;
        }
    );

    auto friends = LoadRobots(
        field.get(),
        data.at("friends"),
        px, py,
        [&factory](int placed) {
            return factory->GenerateFriend(placed);
        },
        [&](int x, int y) {
            return IsOccupied(enemies, x, y);
        }
    );

    const auto& statuses = data.at("statuses");

    if (!statuses.is_array()) {
        throw std::runtime_error("Invalid statuses");
    }

    for (const auto& status : statuses) {
        int x = status.at("x").get<int>();
        int y = status.at("y").get<int>();

        if (!field->IsPassable(x, y)) {
            throw std::runtime_error("Invalid status position");
        }

        if (field->GetCellStatusCount(x, y) >= 2) {
            throw std::runtime_error("Too many statuses");
        }

        field->AddStatusToCell(x, y, LoadStatus(status));
    }

    int oldX = player.GetX();
    int oldY = player.GetY();

    player.SetPosition(px, py);

    try {
        auto level = std::make_unique<Level>(
            player,
            std::move(field),
            std::move(factory),
            std::move(enemies),
            std::move(friends)
        );

        generatedLevel_++;

        return level;

    } catch (...) { // => return old coords
        player.SetPosition(oldX, oldY); 
        throw;
    }

}
