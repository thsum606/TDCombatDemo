#pragma once

#include "combat_defines.h"
#include "tower.h"
#include "i_enemy.h"
#include <vector>
#include <memory>
#include <unordered_map>

namespace td {

class CombatSystem {
public:
    CombatSystem();

    // Tower management
    bool placeTower(const Vec2& pos, TowerType type, const ISpatialIndex* spatial = nullptr);
    bool upgradeTower(int index);
    bool sellTower(int index);
    const std::vector<std::unique_ptr<Tower>>& towers() const { return m_towers; }
    std::vector<std::unique_ptr<Tower>>& towersMutable() { return m_towers; }

    // Gold
    int gold() const { return m_gold; }
    void setGold(int v) { m_gold = v; }
    void addGold(int v) { m_gold += v; }

    // Tick: update all towers, return new bullets
    void update(float dt, const IEnemyView& view, std::vector<std::unique_ptr<Bullet>>& outBullets);

    // Level
    int currentLevel() const { return m_currentLevel; }
    void setCurrentLevel(int lv) { m_currentLevel = lv; }

private:
    std::vector<std::unique_ptr<Tower>> m_towers;
    int m_gold{200};
    int m_currentLevel{1};
};

} // namespace td
