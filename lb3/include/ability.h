#ifndef LAB2_ABILITY_H_
#define LAB2_ABILITY_H_

#include <memory>
#include <string>

class Robot;
class Level;

enum class AbilityKind {
    kAreaStrike, kRangedStrike, kHeal, kTeleport
};

class ISpecialAbility { // virtual class-interface
public:
    virtual ~ISpecialAbility() = default;

    virtual const std::string& GetName() const = 0;
    virtual int GetEnergyCost() const = 0;
    virtual int GetRange() const = 0;
    virtual bool CanUse(const Robot& owner, const Level& game,  int tx, int ty) const = 0;
    virtual void Use(Robot& owner, Level& game, int tx, int ty) const = 0;
    virtual void Upgrade() = 0;
    virtual bool IsUpgradable() const = 0;
};

std::unique_ptr<ISpecialAbility> CreateAbility(AbilityKind kind);
const char* AbilityName(AbilityKind kind);

#endif
