#include "robot.h"

#include <algorithm>
#include <utility>

constexpr int kMaxRank = 10;
constexpr int kHealthBonusPerRank = 20;
constexpr int kAttackBonusPerRank = 3;
constexpr int kEnergyBonusPerRank = 3;
constexpr int kKillExperienceBase = 20;
constexpr int kMinHealth = 1;
constexpr int kMinEnergy = 0;
constexpr int kMinExperienceToRankUp = 1;
constexpr int kMinSpeed = 1;
constexpr int kMinVisibilityRadius = 0;
constexpr int kMinAttack = 0;
constexpr int kMinExperience = 0;

constexpr int kHealAmount = 10;

Robot::Robot(const std::string& name, int health, int max_health,
                int attack, int energy, int max_energy,
                int experience, int experience_to_rank_up, int speed,
                int visibility_radius) {
    name_ = name;
    max_health_ = std::max(max_health, kMinHealth);
    health_ = std::clamp(health, 0, max_health_);
    attack_ = std::max(attack, kMinAttack);
    max_energy_ = std::max(max_energy, kMinEnergy);
    energy_ = std::clamp(energy, 0, max_energy_);
    experience_ = std::max(experience, kMinExperience);
    experience_to_rank_up_ = std::max(experience_to_rank_up, kMinExperienceToRankUp);
    rank_ = 1;
    speed_ = std::max(speed, kMinSpeed);
    visibility_radius_ = std::max(visibility_radius, kMinVisibilityRadius);
    x_ = 0;
    y_= 0;
}

const std::string& Robot::GetName() const { return name_; }
int Robot::GetHealth() const { return health_; }
int Robot::GetMaxHealth() const { return max_health_; }
int Robot::GetAttack() const { return attack_; }
int Robot::GetEnergy() const { return energy_; }
int Robot::GetMaxEnergy() const { return max_energy_; }
int Robot::GetExperience() const { return experience_; }
int Robot::GetExperienceToRankUp() const { return experience_to_rank_up_; }
int Robot::GetRank() const { return rank_; }
int Robot::GetSpeed() const { return speed_; }
int Robot::GetVisibilityRadius() const { return visibility_radius_; }

const std::vector<std::unique_ptr<ISpecialAbility>>& Robot::GetAbilities() const { return abilities_; }
const std::vector<std::unique_ptr<IStatus>>& Robot::GetStatuses() const { return statuses_; }

int Robot::GetX() const { return x_; }
int Robot::GetY() const { return y_; }

bool Robot::IsAlive() const { return health_ > 0; }

void Robot::SetPosition(int x, int y) {
    x_ = x;
    y_ = y;
}

void Robot::SetHealth(int health) {
    health_ = std::clamp(health, 0, max_health_);
}

void Robot::SetMaxHealth(int max_health) {
    max_health_ = std::max(max_health, kMinHealth);
    health_ = std::clamp(health_, 0, max_health_);
}

void Robot::SetAttack(int attack) {
    attack_ = std::max(attack, kMinAttack);
}

void Robot::SetEnergy(int energy) {
    energy_ = std::clamp(energy, 0, max_energy_);
}

void Robot::SetMaxEnergy(int max_energy) {
    max_energy_ = std::max(max_energy, kMinEnergy);
    energy_ = std::clamp(energy_, 0, max_energy_);
}

void Robot::SetExperience(int experience) {
    experience_ = std::max(experience, kMinExperience);
}

void Robot::SetSpeed(int speed) {
    speed_ = std::max(speed, kMinSpeed);
}

void Robot::SetVisibilityRadius(int radius) {
    visibility_radius_ = std::max(radius, kMinVisibilityRadius);
}

void Robot::Interact(Robot& other, bool is_enemy) {
    if (is_enemy) {
        if (!other.IsAlive()) return; // before attack

        other.TakeDamage(attack_);
        if (!other.IsAlive()) {
            AddExperience(other.GetExperience() / 2 + kKillExperienceBase); // + bonus
        }
    } else {
        other.Heal(kHealAmount);
    }
}

void Robot::RegenerateEnergy(int amount) {
    SetEnergy(energy_ + amount);
}

void Robot::TakeDamage(int damage) {
    if (damage <= 0) return;
    SetHealth(health_ - damage);
}

void Robot::Heal(int amount) {
    SetHealth(health_ + amount);
}

void Robot::AddExperience(int amount) {
    if (amount <= 0) return;
    SetExperience(experience_ + amount);
    TryRankUp();
}

void Robot::TryRankUp() {
    while (experience_ >= experience_to_rank_up_ && rank_ < kMaxRank) {
        experience_ -= experience_to_rank_up_;
        rank_++;
        SetMaxHealth(max_health_ + kHealthBonusPerRank);
        SetHealth(max_health_);
        SetAttack(attack_ + kAttackBonusPerRank);
        SetMaxEnergy(max_energy_ + kEnergyBonusPerRank);
        SetEnergy(max_energy_);
    }
}

// statuses
bool Robot::IsMovementBlocked() const {
    for (const auto& s : statuses_) if (s->BlocksMovement()) return true;
    return false;
}
bool Robot::AreAbilitiesBlocked() const {
    for (const auto& s : statuses_) if (s->BlocksAbilities()) return true;
    return false;
}

bool Robot::HasStatus(const std::string& name) const {
    for (const auto& s : statuses_) if (s->GetName() == name) return true;
    return false;
}

void Robot::AddStatus(std::unique_ptr<IStatus> status) {
    if (!status) return;
    if (status->GetName() == "Перегрузка" && HasStatus("Перегрузка")) return;   // одна

    for (const auto& current : statuses_) {
        if (current->Merge(*status)) return;
    }

    status->OnApply(*this);
    statuses_.push_back(std::move(status));
}

void Robot::ClearStatuses() {
    for (auto& status : statuses_) {
        status->OnRemove(*this);
    }
    statuses_.clear();
}

void Robot::OnAbilityAttempted() { //  for overloading
    for (auto it = statuses_.begin(); it != statuses_.end(); ) {
        if ((*it)->OnAbilityUsed()) it = statuses_.erase(it); 
        else ++it;  // снимается при попытке применить способность (способность сработает на след. ход)
    }
}

void Robot::EndTurn() { // for statuses(deleting)
    for (auto it = statuses_.begin(); it != statuses_.end(); ) {
        if ((*it)->OnTurnEnd(*this)) it = statuses_.erase(it);
        // *this - передаёт текущ. робота для обраб. статуса в конце хода
        else ++it;
    }
}

void Robot::ApplyDamage(int damage) {
    if (damage <= 0) return;
    int remaining = damage;
    for (auto it = statuses_.begin(); it != statuses_.end(); ) {
        remaining = (*it)->OnDamageTaken(remaining);
        if ((*it)->ShouldRemoveAfterDamage()) it = statuses_.erase(it);
        else ++it;
        if (remaining <= 0) break;
    }
    if (remaining > 0) TakeDamage(remaining);
}

// abilities
bool Robot::HasAbility(AbilityKind kind) const {
    for (const auto& a : abilities_) {
        if (a->GetName() == AbilityName(kind)) return true;
    }
    return false;
}

void Robot::AddAbility(AbilityKind kind) {
    if (!HasAbility(kind)) abilities_.push_back(CreateAbility(kind));
}

bool Robot::TryUseAbility(Level& game, AbilityKind kind, int tx, int ty) {
    if (!IsAlive()) return false;
    if (AreAbilitiesBlocked()) { OnAbilityAttempted(); return false; } // has overloading?

    for (auto& a : abilities_) {
        if (a->GetName() != AbilityName(kind)) continue;
        if (!a->CanUse(*this, game, tx, ty)) return false;
        if (GetEnergy() < a->GetEnergyCost()) return false;
        SetEnergy(GetEnergy() - a->GetEnergyCost());
        a->Use(*this, game, tx, ty);
        return true;
    }
    return false;
}

void Robot::UpgradeAbility(AbilityKind kind) {
    for (auto& a : abilities_) {
        if (a->GetName() == AbilityName(kind) && a->IsUpgradable()) {
            a->Upgrade();
            return;
        }
    }
}
