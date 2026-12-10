#ifndef CONSOLE_INPUT_H_
#define CONSOLE_INPUT_H_

#include "command.h"
#include "console_renderer.h"

#include <memory>
#include <map>
#include <string>

class ConsoleInput {
public:
    ConsoleInput();

    std::unique_ptr<ICommand> ReadCommand(Level& level, char command);
    char ReadKey();

    const std::map<std::string, char>& GetControls() const {
        return controls_;
    }

    AbilityKind ChooseAbility(
        const Robot& robot,
        bool rank_up,
        const ConsoleRenderer& renderer
    );

    bool IsExit(char command) const;
    bool IsToggleMode(char command) const;
private:
    std::unique_ptr<ICommand> ReadMoveCommand(Level& level, char command);
    std::unique_ptr<ICommand> ReadItemCommand(Level& level);
    std::unique_ptr<AbilityCommand> ReadAbilityCommand(Level& level, char command);

    std::map<std::string, char> controls_ = {
        {"up", 'w'},
        {"down", 's'},
        {"left", 'a'},
        {"right", 'd'},
        {"ability1", '1'},
        {"ability2", '2'},
        {"ability3", '3'},
        {"ability4", '4'},
        {"inventory", 'i'},
        {"toggle_mode", 'v'},
        {"end_turn", 'e'},
        {"exit", 'q'}
    };
};

#endif