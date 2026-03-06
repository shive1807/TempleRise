#include "engine/CombatSystem.hpp"

namespace engine {

void CombatSystem::registerFighter(const Fighter& fighter) {
    m_fighters[fighter.id] = fighter;
}

void CombatSystem::update(double dtSeconds) {
    for (auto& [_, fighter] : m_fighters) {
        fighter.stateTimeSeconds += dtSeconds;
        advanceState(fighter);
    }
}

void CombatSystem::queueLightAttack(const int fighterId) {
    auto it = m_fighters.find(fighterId);
    if (it == m_fighters.end()) {
        return;
    }

    Fighter& fighter = it->second;
    if (fighter.state == CombatState::Idle) {
        fighter.state = CombatState::LightAttack1;
        fighter.stateTimeSeconds = 0.0;
        return;
    }

    if (fighter.state == CombatState::LightAttack1 && fighter.stateTimeSeconds > 0.1) {
        fighter.state = CombatState::LightAttack2;
        fighter.stateTimeSeconds = 0.0;
    }
}

void CombatSystem::queueHeavyAttack(const int fighterId) {
    auto it = m_fighters.find(fighterId);
    if (it == m_fighters.end()) {
        return;
    }

    Fighter& fighter = it->second;
    if (fighter.state == CombatState::Idle) {
        fighter.state = CombatState::HeavyAttack;
        fighter.stateTimeSeconds = 0.0;
    }
}

void CombatSystem::queueDodge(const int fighterId) {
    auto it = m_fighters.find(fighterId);
    if (it == m_fighters.end()) {
        return;
    }

    Fighter& fighter = it->second;
    if (fighter.state != CombatState::Stunned) {
        fighter.state = CombatState::Dodge;
        fighter.stateTimeSeconds = 0.0;
    }
}

void CombatSystem::advanceState(Fighter& fighter) {
    switch (fighter.state) {
        case CombatState::LightAttack1:
            if (fighter.stateTimeSeconds >= 0.35) {
                fighter.state = CombatState::Idle;
                fighter.stateTimeSeconds = 0.0;
            }
            break;
        case CombatState::LightAttack2:
            if (fighter.stateTimeSeconds >= 0.45) {
                fighter.state = CombatState::Idle;
                fighter.stateTimeSeconds = 0.0;
            }
            break;
        case CombatState::HeavyAttack:
            if (fighter.stateTimeSeconds >= 0.65) {
                fighter.state = CombatState::Idle;
                fighter.stateTimeSeconds = 0.0;
            }
            break;
        case CombatState::Dodge:
            if (fighter.stateTimeSeconds >= 0.20) {
                fighter.state = CombatState::Idle;
                fighter.stateTimeSeconds = 0.0;
            }
            break;
        case CombatState::Stunned:
            if (fighter.stateTimeSeconds >= 1.0) {
                fighter.state = CombatState::Idle;
                fighter.stateTimeSeconds = 0.0;
            }
            break;
        case CombatState::Idle:
            break;
    }
}

}  // namespace engine
