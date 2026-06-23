#include "combat_system.h"

namespace td {

CombatSystem::CombatSystem() {
    m_gold = 200;
}

bool CombatSystem::placeTower(const Vec2& pos, TowerType type, const ISpatialIndex* spatial) {
    TowerModel model = makeTowerModel(type, 1);
    int cost = model.baseCost;
    if (m_gold < cost) return false;

    std::unique_ptr<Tower> tower;
    switch (type) {
    case TowerType::Arrow:
        tower = std::make_unique<ArrowTower>(pos, 1);
        break;
    case TowerType::Cannon:
        tower = std::make_unique<CannonTower>(pos, 1, spatial);
        break;
    case TowerType::Slow:
        tower = std::make_unique<SlowTower>(pos, 1);
        break;
    }
    m_gold -= cost;
    m_towers.push_back(std::move(tower));
    return true;
}

bool CombatSystem::upgradeTower(int index) {
    if (index < 0 || index >= static_cast<int>(m_towers.size())) return false;
    return m_towers[index]->tryUpgrade(m_gold);
}

bool CombatSystem::sellTower(int index) {
    if (index < 0 || index >= static_cast<int>(m_towers.size())) return false;
    int refund = m_towers[index]->model().sellValue();
    m_gold += refund;
    m_towers.erase(m_towers.begin() + index);
    return true;
}

void CombatSystem::update(float dt, const IEnemyView& view, std::vector<std::unique_ptr<Bullet>>& outBullets) {
    for (auto& tower : m_towers) {
        tower->update(dt, view, outBullets);
    }
}

} // namespace td
