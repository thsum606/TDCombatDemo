#pragma once

#include "i_enemy.h"
#include "spatial_grid.h"
#include <memory>
#include <vector>
#include <optional>

namespace td {

enum class BulletSteeringMode {
    Homing,
    Intercept
};

class Bullet {
public:
    Bullet(const Vec2& startPos,
           EntityHandle target,
           const HitPayload& payload,
           float speed,
           float hitRadius,
           float maxLifeSec,
           float maxTravelDistance,
           BulletSteeringMode steeringMode);
    virtual ~Bullet() = default;
    virtual void update(float dt, const IEnemyView& view, ICombatSink& sink);
    bool isExpired() const;
    Vec2 getPosition() const;
    DamageType getDamageType() const { return m_payload.damage.type; }
    bool isSplash() const { return m_payload.damage.type == DamageType::Explosive; }

protected:
    virtual void onHit(const Vec2& hitPos, const IEnemyView& view, ICombatSink& sink);
    virtual bool canExplodeWithoutAliveTarget() const;
    bool computeInterceptPoint(const Vec2& shooterPos,
                               float bulletSpeed,
                               const Vec2& targetPos,
                               const Vec2& targetVel,
                               Vec2& outPoint) const;
    static bool segmentCircleIntersect(
        const Vec2& p0, const Vec2& p1, const Vec2& center, float radius, Vec2& outHitPoint);

protected:
    Vec2 m_pos{};
    Vec2 m_prevPos{};
    Vec2 m_lastKnownTargetPos{};
    Vec2 m_velocityDir{1.0f, 0.0f};
    Vec2 m_fixedAimPoint{};
    bool m_hasFixedAim{false};
    EntityHandle m_target{};
    HitPayload m_payload{};
    float m_speed{0.0f};
    float m_hitRadius{1.0f};
    float m_maxLifeSec{1.0f};
    float m_maxTravelDistance{100.0f};
    float m_lifeSec{0.0f};
    float m_travelDistance{0.0f};
    bool m_expired{false};
    bool m_hasHit{false};
    bool m_hasLastKnownPos{false};
    BulletSteeringMode m_steeringMode{BulletSteeringMode::Homing};
};

class HomingBullet final : public Bullet {
public:
    HomingBullet(const Vec2& startPos, EntityHandle target, const HitPayload& payload);
};

class InterceptBullet final : public Bullet {
public:
    InterceptBullet(const Vec2& startPos, EntityHandle target, const HitPayload& payload);
};

class SplashBullet final : public Bullet {
public:
    SplashBullet(const Vec2& startPos,
                 EntityHandle target,
                 const HitPayload& directPayload,
                 const HitPayload& splashPayload,
                 const ISpatialIndex* spatial,
                 float splashRadius,
                 BulletSteeringMode steeringMode = BulletSteeringMode::Intercept);
protected:
    void onHit(const Vec2& hitPos, const IEnemyView& view, ICombatSink& sink) override;
    bool canExplodeWithoutAliveTarget() const override;
private:
    HitPayload m_directPayload{};
    HitPayload m_splashPayload{};
    const ISpatialIndex* m_spatial{nullptr};
    float m_splashRadius{0.0f};
};

class SlowBullet final : public Bullet {
public:
    SlowBullet(const Vec2& startPos, EntityHandle target, const HitPayload& payload);
};

} // namespace td
