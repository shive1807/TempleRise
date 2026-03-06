#include "engine/World.hpp"

namespace engine {

World::World() {
    m_combatSystem.registerFighter(Fighter{
        .id = 1,
        .name = "Aegon",
        .health = 150,
        .state = CombatState::Idle
    });
}

void World::update(const double dtSeconds) {
    m_combatSystem.update(dtSeconds);
}

CombatSystem& World::combat() {
    return m_combatSystem;
}

}  // namespace engine
