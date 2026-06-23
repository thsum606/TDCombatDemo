#pragma once

#include "i_enemy.h"
#include "status_effect.h"
#include <vector>
#include <memory>
#include <unordered_map>

namespace td {

class EnemySample : public IEnemy {
public:
    EnemySample(EntityHandle handle, EnemyType type, const Vec2& startPos, const Vec2& velocity,
                float maxHp, float collisionRadius);
    ~EnemySample() override = default;

    // IEnemy interface
    EntityHandle handle() const override;
    bool isAlive() const override;
    Vec2 getPosition() const override;
    Vec2 getVelocity() const override;
    float getHP() const override;
    float getMaxHP() const override;
    float getPathProgress() const override;
    float getCollisionRadius() const override;
    void applyHit(const HitPayload& hit) override;

    // IStatusEffectTarget interface
    void applyStatusEffect(const StatusEffect& effect) override;
    void updateStatusEffects(float dt) override;
    void clearAllStatusEffects() override;

    // Extra movement logic
    void tickMovement(float dt);
    void setWaypoints(const std::vector<Vec2>& waypoints);
    bool hasReachedEnd() const;
    float getSpeed() const { return m_speed; }

    EnemyType enemyType() const { return m_type; }

private:
    EntityHandle m_handle;
    EnemyType m_type;
    Vec2 m_pos;
    Vec2 m_velocity;
    float m_maxHp;
    float m_hp;
    float m_collisionRadius;
    float m_pathProgress; // 0..1
    float m_speed{60.0f};
    std::vector<Vec2> m_waypoints;
    int m_currentWaypoint{0};
    StatusEffectManager m_statusMgr;
    bool m_alive;
};

class EnemyWorldSample : public IEnemyView, public ICombatSink {
public:
    EnemyWorldSample();
    EntityHandle spawnEnemy(EnemyType type, const Vec2& startPos, const Vec2& velocity,
                            float maxHp, float collisionRadius);
    bool removeEnemy(EntityHandle h);
    void tick(float dt);

    // IEnemyView
    bool isAlive(EntityHandle h) const override;
    std::optional<Vec2> positionOf(EntityHandle h) const override;
    std::optional<Vec2> velocityOf(EntityHandle h) const override;
    std::optional<float> hpOf(EntityHandle h) const override;
    std::optional<float> pathProgressOf(EntityHandle h) const override;
    std::optional<float> collisionRadiusOf(EntityHandle h) const override;
    std::vector<EntityHandle> aliveEnemiesSnapshot() const override;

    // ICombatSink
    bool applyHit(EntityHandle target, const HitPayload& hit) override;

    // Expose internal enemy list (for debug/cleanup)
    const std::vector<std::unique_ptr<EnemySample>>& enemies() const;
    std::vector<std::unique_ptr<EnemySample>>& enemiesMutable();

private:
    EnemySample* findEnemy(EntityHandle h) const;
    uint32_t m_nextId{1};
    std::vector<std::unique_ptr<EnemySample>> m_enemies;
};

} // namespace td
