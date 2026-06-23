#pragma once

#include "combat_defines.h"
#include <optional>
#include <vector>

namespace td {

struct StatusEffect {
    StatusEffectType type{StatusEffectType::Slow};
    float magnitude{0.0f};
    float durationSec{0.0f};
    float remainingSec{0.0f};
    float tickIntervalSec{0.0f};
    float tickAccumulatorSec{0.0f};
    uint32_t sourceId{0};
    int stacks{1};
    int maxStacks{1};
};

class IStatusEffectTarget {
public:
    virtual ~IStatusEffectTarget() = default;
    virtual void applyStatusEffect(const StatusEffect& effect) = 0;
    virtual void updateStatusEffects(float dt) = 0;
    virtual void clearAllStatusEffects() = 0;
};

class IEnemy : public IStatusEffectTarget {
public:
    virtual ~IEnemy() = default;
    virtual EntityHandle handle() const = 0;
    virtual bool isAlive() const = 0;
    virtual Vec2 getPosition() const = 0;
    virtual Vec2 getVelocity() const = 0;
    virtual float getHP() const = 0;
    virtual float getMaxHP() const = 0;
    virtual float getPathProgress() const = 0;
    virtual float getCollisionRadius() const = 0;
    virtual void applyHit(const HitPayload& hit) = 0;
};

class IEnemyView {
public:
    virtual ~IEnemyView() = default;
    virtual bool isAlive(EntityHandle h) const = 0;
    virtual std::optional<Vec2> positionOf(EntityHandle h) const = 0;
    virtual std::optional<Vec2> velocityOf(EntityHandle h) const = 0;
    virtual std::optional<float> hpOf(EntityHandle h) const = 0;
    virtual std::optional<float> pathProgressOf(EntityHandle h) const = 0;
    virtual std::optional<float> collisionRadiusOf(EntityHandle h) const = 0;
    virtual std::vector<EntityHandle> aliveEnemiesSnapshot() const = 0;
};

class ICombatSink {
public:
    virtual ~ICombatSink() = default;
    virtual bool applyHit(EntityHandle target, const HitPayload& hit) = 0;
};

} // namespace td
