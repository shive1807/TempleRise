#pragma once

#include "engine/CombatSystem.hpp"

namespace engine {

class World {
public:
    World();
    void update(double dtSeconds);
    CombatSystem& combat();

private:
    CombatSystem m_combatSystem;
};

}  // namespace engine
