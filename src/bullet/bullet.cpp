#include "bullet.h"
#include <cmath>
#include <algorithm>
#include <unordered_set>
// 新增音频管理器头文件
#include "../audio/AudioManager.h"

namespace td {

static inline float sqr(float v) { return v * v; }

Bullet::Bullet(const Vec2& startPos,
               EntityHandle target,
               const HitPayload& payload,
               float speed,
               float hitRadius,
               float maxLifeSec,
               float maxTravelDistance,
               BulletSteeringMode steeringMode)
    : m_pos(startPos),
      m_prevPos(startPos),
      m_target(target),
      m_payload(payload),
      m_speed(std::max(0.0f, speed)),
      m_hitRadius(std::max(0.1f, hitRadius)),
      m_maxLifeSec(std::max(0.05f, maxLifeSec)),
      m_maxTravelDistance(std::max(1.0f, maxTravelDistance)),
      m_steeringMode(steeringMode) {}

bool Bullet::isExpired() const { return m_expired; }
Vec2 Bullet::getPosition() const { return m_pos; }

bool Bullet::segmentCircleIntersect(
    const Vec2& p0, const Vec2& p1, const Vec2& center, float radius, Vec2& outHitPoint)
{
    Vec2 d = p1 - p0;
    Vec2 f = p0 - center;
    float a = dot(d, d);
    if (a <= 1e-8f) {
        if (lengthSq(p0 - center) <= radius * radius) {
            outHitPoint = p0;
            return true;
        }
        return false;
    }
    float b = 2.0f * dot(f, d);
    float c = dot(f, f) - radius * radius;
    float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f) return false;
    float s = std::sqrt(disc);
    float t1 = (-b - s) / (2.0f * a);
    float t2 = (-b + s) / (2.0f * a);
    float t = -1.0f;
    if (t1 >= 0.0f && t1 <= 1.0f) t = t1;
    else if (t2 >= 0.0f && t2 <= 1.0f) t = t2;
    if (t < 0.0f) return false;
    outHitPoint = p0 + d * t;
    return true;
}

bool Bullet::computeInterceptPoint(const Vec2& shooterPos,
                                   float bulletSpeed,
                                   const Vec2& targetPos,
                                   const Vec2& targetVel,
                                   Vec2& outPoint) const
{
    Vec2 r = targetPos - shooterPos;
    float a = dot(targetVel, targetVel) - bulletSpeed * bulletSpeed;
    float b = 2.0f * dot(r, targetVel);
    float c = dot(r, r);
    if (std::fabs(a) < 1e-6f) {
        if (std::fabs(b) < 1e-6f) return false;
        float t = -c / b;
        if (t <= 0.0f) return false;
        outPoint = targetPos + targetVel * t;
        return true;
    }
    float disc = b * b - 4.0f * a * c;
    if (disc < 0.0f) return false;
    float s = std::sqrt(disc);
    float t1 = (-b - s) / (2.0f * a);
    float t2 = (-b + s) / (2.0f * a);
    float t = std::numeric_limits<float>::infinity();
    if (t1 > 0.0f) t = std::min(t, t1);
    if (t2 > 0.0f) t = std::min(t, t2);
    if (!std::isfinite(t)) return false;
    outPoint = targetPos + targetVel * t;
    return true;
}

bool Bullet::canExplodeWithoutAliveTarget() const { return false; }

void Bullet::onHit(const Vec2&, const IEnemyView& view, ICombatSink& sink) {
    if (m_target.valid() && view.isAlive(m_target)) {
        sink.applyHit(m_target, m_payload);
    }
    // 普通子弹命中音效
    AudioManager::instance().playSFX("sfx_hit.wav");
}

void Bullet::update(float dt, const IEnemyView& view, ICombatSink& sink)
{
    if (m_expired) return;
    if (dt <= 0.0f) return;

    m_lifeSec += dt;
    // Hard lifetime cap: no bullet lives longer than 2.5 seconds
    if (m_lifeSec >= 2.5f) {
        m_expired = true;
        return;
    }
    if (m_lifeSec >= m_maxLifeSec) {
        if (!m_hasHit && canExplodeWithoutAliveTarget()) onHit(m_pos, view, sink);
        m_expired = true;
        return;
    }

    m_prevPos = m_pos;
    bool targetAlive = m_target.valid() && view.isAlive(m_target);
    Vec2 aimPoint = m_pos;

    if (targetAlive) {
        auto posOpt = view.positionOf(m_target);
        if (posOpt.has_value()) {
            m_lastKnownTargetPos = *posOpt;
            m_hasLastKnownPos = true;
        }

        if (m_steeringMode == BulletSteeringMode::Intercept) {
            // FIXED: only set fixed aim point when intercept calculation succeeds
            if (!m_hasFixedAim) {
                auto vOpt = view.velocityOf(m_target);
                if (posOpt.has_value() && vOpt.has_value()) {
                    Vec2 intercept{};
                    bool ok = computeInterceptPoint(m_pos, m_speed, *posOpt, *vOpt, intercept);
                    if (ok) {
                        m_fixedAimPoint = intercept;
                        m_hasFixedAim = true;
                    }
                    // On failure, don't set fixed point; retry next frame
                } else if (posOpt.has_value()) {
                    // No velocity info, fall back to current position as fixed point
                    m_fixedAimPoint = *posOpt;
                    m_hasFixedAim = true;
                }
            }
            if (m_hasFixedAim) {
                aimPoint = m_fixedAimPoint;
            } else if (m_hasLastKnownPos) {
                aimPoint = m_lastKnownTargetPos;
            }
        } else { // Homing
            if (posOpt.has_value()) aimPoint = *posOpt;
            else if (m_hasLastKnownPos) aimPoint = m_lastKnownTargetPos;
        }
    } else {
        if (m_hasLastKnownPos) {
            aimPoint = m_lastKnownTargetPos;
        } else {
            if (!canExplodeWithoutAliveTarget()) {
                m_expired = true;
                return;
            }
            aimPoint = m_pos + m_velocityDir * (m_speed * dt);
        }
    }

    Vec2 to = aimPoint - m_pos;
    float len = length(to);
    if (len > 1e-6f) {
        m_velocityDir = to * (1.0f / len);
    }

    float step = m_speed * dt;
    m_pos = m_pos + m_velocityDir * step;
    m_travelDistance += step;

    if (m_travelDistance >= m_maxTravelDistance) {
        if (!m_hasHit && canExplodeWithoutAliveTarget()) onHit(m_pos, view, sink);
        m_expired = true;
        return;
    }

    // ---- Fix: retarget when intercept aim point was reached or stale ----
    if (m_hasFixedAim && !m_hasHit) {
        float dToAimSq = lengthSq(m_pos - m_fixedAimPoint);
        // Close to aim point → clear fixed aim to allow recompute next frame
        bool nearAim = dToAimSq < m_hitRadius * m_hitRadius * 9.0f;
        // Or we've been flying long enough with no hit → force retarget
        bool stale = m_lifeSec > m_maxLifeSec * 0.4f;
        if (nearAim || stale) {
            m_hasFixedAim = false;
        }
    }

    bool hit = false;
    Vec2 hitPoint{};
    if (targetAlive) {
        auto posOpt = view.positionOf(m_target);
        auto rOpt = view.collisionRadiusOf(m_target);
        if (posOpt.has_value()) {
            float r = rOpt.value_or(8.0f);
            hit = segmentCircleIntersect(m_prevPos, m_pos, *posOpt, m_hitRadius + r, hitPoint);
        }
    } else if (canExplodeWithoutAliveTarget() && m_hasLastKnownPos) {
        hit = segmentCircleIntersect(m_prevPos, m_pos, m_lastKnownTargetPos, m_hitRadius, hitPoint);
    }

    if (hit && !m_hasHit) {
        m_hasHit = true;
        onHit(hitPoint, view, sink);
        m_expired = true;
    }

    // Non-splash bullets: expire when target is dead and bullet reaches last known pos
    if (!m_expired && !targetAlive && m_hasLastKnownPos && !canExplodeWithoutAliveTarget()) {
        float dCurrSq = lengthSq(m_pos - m_lastKnownTargetPos);
        float dPrevSq = lengthSq(m_prevPos - m_lastKnownTargetPos);
        float threshold = m_hitRadius + m_speed * dt * 2.0f;
        bool near = dCurrSq <= threshold * threshold;
        bool passed = (dPrevSq < dCurrSq) && (dPrevSq < threshold * threshold);
        if (near || passed) {
            m_expired = true;
        }
    }
}

// Bullet subclasses
HomingBullet::HomingBullet(const Vec2& startPos, EntityHandle target, const HitPayload& payload)
    : Bullet(startPos, target, payload, 320.0f, 8.0f, 3.0f, 1500.0f, BulletSteeringMode::Homing) {}

InterceptBullet::InterceptBullet(const Vec2& startPos, EntityHandle target, const HitPayload& payload)
    : Bullet(startPos, target, payload, 360.0f, 8.0f, 3.0f, 1600.0f, BulletSteeringMode::Intercept) {}

SplashBullet::SplashBullet(const Vec2& startPos,
                           EntityHandle target,
                           const HitPayload& directPayload,
                           const HitPayload& splashPayload,
                           const ISpatialIndex* spatial,
                           float splashRadius,
                           BulletSteeringMode steeringMode)
    : Bullet(startPos, target, directPayload, 220.0f, 10.0f, 4.0f, 1800.0f, steeringMode),
      m_directPayload(directPayload),
      m_splashPayload(splashPayload),
      m_spatial(spatial),
      m_splashRadius(std::max(0.0f, splashRadius)) {}

bool SplashBullet::canExplodeWithoutAliveTarget() const { return true; }

void SplashBullet::onHit(const Vec2& hitPos, const IEnemyView& view, ICombatSink& sink)
{
    // 先执行父类命中逻辑+基础命中音效
    Bullet::onHit(hitPos, view, sink);
    // 爆炸额外音效
    AudioManager::instance().playSFX("sfx_explosion.wav");

    if (m_target.valid() && view.isAlive(m_target)) {
        sink.applyHit(m_target, m_directPayload);
    }
    if (!m_spatial || m_splashRadius <= 0.0f) return;
    auto cands = m_spatial->queryCircle(hitPos, m_splashRadius);
    float r2 = m_splashRadius * m_splashRadius;
    std::unordered_set<uint64_t> dedup;
    dedup.reserve(cands.size() * 2 + 1);
    for (const auto& h : cands) {
        uint64_t key = (static_cast<uint64_t>(h.id) << 32) | h.generation;
        if (!dedup.insert(key).second) continue;
        if (!h.valid() || !view.isAlive(h)) continue;
        auto p = view.positionOf(h);
        if (!p.has_value()) continue;
        if (lengthSq(*p - hitPos) <= r2) {
            if (!(h == m_target)) {
                sink.applyHit(h, m_splashPayload);
            }
        }
    }
}

SlowBullet::SlowBullet(const Vec2& startPos, EntityHandle target, const HitPayload& payload)
    : Bullet(startPos, target, payload, 350.0f, 7.0f, 2.5f, 1400.0f, BulletSteeringMode::Homing) {}

} // namespace td
