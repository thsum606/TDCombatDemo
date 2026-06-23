#pragma once

#include "combat_defines.h"
#include "i_enemy.h"
#include "i_target_provider.h"
#include "bullet.h"
#include <memory>
#include <vector>
#include <cmath>

namespace td {

struct TowerModel {
    TowerType type{TowerType::Arrow};
    int level{1};
    int maxLevel{3};
    float baseDamage{0.0f};
    float baseRange{0.0f};
    float baseCooldown{1.0f};
    float splashRadius{0.0f};
    float slowPercent{0.0f};
    float slowDuration{0.0f};
    int baseCost{0};

    TowerStats stats() const;
    int upgradeCost() const;
    int sellValue() const;
};

TowerModel makeTowerModel(TowerType type, int level = 1);

class Tower {
public:
    Tower(const Vec2& pos, const TowerModel& model);
    virtual ~Tower() = default;

    virtual void update(float dt, const IEnemyView& view, std::vector<std::unique_ptr<Bullet>>& outBullets);
    virtual void fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets);

    const Vec2& pos() const { return m_pos; }
    const TowerModel& model() const { return m_model; }
    TowerModel& modelRef() { return m_model; }
    bool tryUpgrade(int& playerGold);
    TargetingPipeline& pipeline() { return m_pipeline; }
    TowerType towerType() const { return m_model.type; }
    int level() const { return m_model.level; }
    float range() const { return m_model.stats().range; }
    float damage() const { return m_model.stats().damage; }

protected:
    Vec2 m_pos;
    TowerModel m_model;
    TargetingPipeline m_pipeline;
    float m_timeSinceLastAttack{0.0f};
};

class ArrowTower final : public Tower {
public:
    ArrowTower(const Vec2& pos, int level = 1);
    void fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets) override;
};

class CannonTower final : public Tower {
public:
    CannonTower(const Vec2& pos, int level = 1, const ISpatialIndex* spatial = nullptr);
    void fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets) override;
private:
    const ISpatialIndex* m_spatial{nullptr};
};

class SlowTower final : public Tower {
public:
    SlowTower(const Vec2& pos, int level = 1);
    void fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets) override;
};

} // namespace td
