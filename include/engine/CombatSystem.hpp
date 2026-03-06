#pragma once

#include <string>
#include <unordered_map>

namespace engine {

enum class CombatState {
    Idle,
    LightAttack1,
    LightAttack2,
    HeavyAttack,
    Dodge,
    Stunned
};

struct Fighter {
    int id = 0;
    std::string name = "Unnamed";
    int health = 100;
    CombatState state = CombatState::Idle;
    double stateTimeSeconds = 0.0;
};

class CombatSystem {
public:
    void registerFighter(const Fighter& fighter);
    void update(double dtSeconds);
    void queueLightAttack(int fighterId);
    void queueHeavyAttack(int fighterId);
    void queueDodge(int fighterId);

private:
    void advanceState(Fighter& fighter);
    std::unordered_map<int, Fighter> m_fighters;
};

}  // namespace engine
