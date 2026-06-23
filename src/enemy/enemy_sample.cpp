#include "enemy_sample.h"
#include "status_effect.h"
#include <cmath>

namespace td {

// --- EnemySample ---

EnemySample::EnemySample(EntityHandle handle, EnemyType type, const Vec2& startPos, const Vec2& velocity,
                         float maxHp, float collisionRadius)
    : m_handle(handle),
      m_type(type),
      m_pos(startPos),
      m_velocity(velocity),
      m_maxHp(maxHp),
      m_hp(maxHp),
      m_collisionRadius(collisionRadius),
      m_pathProgress(0.0f),
      m_speed(length(velocity)),
      m_alive(true) {}

EntityHandle EnemySample::handle() const { return m_handle; }
bool EnemySample::isAlive() const { return m_alive && m_hp > 0.0f; }
Vec2 EnemySample::getPosition() const { return m_pos; }
Vec2 EnemySample::getVelocity() const { return m_velocity; }
float EnemySample::getHP() const { return m_hp; }
float EnemySample::getMaxHP() const { return m_maxHp; }
float EnemySample::getPathProgress() const { return m_pathProgress; }
float EnemySample::getCollisionRadius() const { return m_collisionRadius; }

void EnemySample::applyHit(const HitPayload& hit) {
    if (!m_alive || m_hp <= 0.0f) return;
    float dmg = hit.damage.amount;
    float vulnBonus = m_statusMgr.vulnerabilityBonus();
    dmg *= (1.0f + vulnBonus);
    m_hp -= dmg;
    if (m_hp <= 0.0f) {
        m_hp = 0.0f;
        m_alive = false;
    }
    // Apply status effects
    if (hit.slow.has_value()) {
        StatusEffect se;
        se.type = StatusEffectType::Slow;
        se.magnitude = hit.slow->slowPercent;
        se.durationSec = hit.slow->durationSec;
        se.sourceId = m_handle.id;
        m_statusMgr.apply(se);
    }
    if (hit.poison.has_value()) {
        StatusEffect se;
        se.type = StatusEffectType::Poison;
        se.magnitude = hit.poison->dps;
        se.durationSec = hit.poison->durationSec;
        se.tickIntervalSec = hit.poison->tickIntervalSec;
        se.maxStacks = hit.poison->maxStacks;
        se.sourceId = m_handle.id;
        m_statusMgr.apply(se);
    }
    if (hit.stun.has_value()) {
        StatusEffect se;
        se.type = StatusEffectType::Stun;
        se.durationSec = hit.stun->durationSec;
        se.sourceId = m_handle.id;
        m_statusMgr.apply(se);
    }
    if (hit.vulnerability.has_value()) {
        StatusEffect se;
        se.type = StatusEffectType::Vulnerability;
        se.magnitude = hit.vulnerability->extraDamageTakenPercent;
        se.durationSec = hit.vulnerability->durationSec;
        se.sourceId = m_handle.id;
        m_statusMgr.apply(se);
    }
}

void EnemySample::applyStatusEffect(const StatusEffect& effect) {
    m_statusMgr.apply(effect);
}

void EnemySample::updateStatusEffects(float dt) {
    // Create context for status handlers
    class EnemyStatusContext : public IStatusRuntimeContext {
    public:
        EnemyStatusContext(EnemySample* owner) : m_owner(owner) {}
        bool isAlive() const override { return m_owner->isAlive(); }
        void applyDirectDamage(float amount, DamageType) override {
            m_owner->m_hp -= amount;
            if (m_owner->m_hp <= 0.0f) {
                m_owner->m_hp = 0.0f;
                m_owner->m_alive = false;
            }
        }
    private:
        EnemySample* m_owner;
    };
    EnemyStatusContext ctx(this);
    m_statusMgr.update(dt, ctx);
}

void EnemySample::clearAllStatusEffects() {
    m_statusMgr.clear();
}

void EnemySample::setWaypoints(const std::vector<Vec2>& waypoints) {
    m_waypoints = waypoints;
    m_currentWaypoint = 0;
}

bool EnemySample::hasReachedEnd() const {
    return !m_waypoints.empty() && m_currentWaypoint >= static_cast<int>(m_waypoints.size());
}

void EnemySample::tickMovement(float dt) {
    if (!m_alive || m_hp <= 0.0f) return;
    if (m_statusMgr.isStunned()) return;
    float slowMult = m_statusMgr.slowMultiplier();

    if (m_waypoints.empty()) {
        // Fallback: simple linear movement in velocity direction
        m_pos = m_pos + m_velocity * slowMult * dt;
        m_pathProgress += dt * 0.05f;
        if (m_pathProgress > 1.0f) m_pathProgress = 1.0f;
        return;
    }

    if (m_currentWaypoint >= static_cast<int>(m_waypoints.size())) {
        m_pathProgress = 1.0f;
        return;
    }

    Vec2 target = m_waypoints[m_currentWaypoint];
    Vec2 dir = target - m_pos;
    float dist = length(dir);
    float step = m_speed * slowMult * dt;

    // ---- Update velocity to reflect actual movement direction ----
    if (dist > 1e-6f) {
        Vec2 nd = dir * (1.0f / dist);
        m_velocity = nd * m_speed * slowMult;  // actual speed + direction + slow
    }

    if (dist <= step + 1.0f) {
        m_pos = target;
        m_currentWaypoint++;
        if (m_currentWaypoint >= static_cast<int>(m_waypoints.size())) {
            m_pathProgress = 1.0f;
            return;
        }
    } else {
        m_pos = m_pos + normalize(dir) * step;
    }

    // Compute path progress: completed waypoints + progress to next
    int totalSegs = static_cast<int>(m_waypoints.size());
    if (totalSegs <= 1) {
        m_pathProgress = m_currentWaypoint > 0 ? 1.0f : 0.0f;
    } else {
        // Approximate: use waypoint index as progress
        float baseProgress = static_cast<float>(m_currentWaypoint) / (totalSegs - 1);
        if (m_currentWaypoint < totalSegs) {
            Vec2 a = (m_currentWaypoint > 0) ? m_waypoints[m_currentWaypoint - 1] : m_pos;
            Vec2 b = m_waypoints[m_currentWaypoint];
            float segLen = length(b - a);
            float progInSeg = (segLen > 0.01f) ? (1.0f - length(b - m_pos) / segLen) : 1.0f;
            float segFrac = 1.0f / (totalSegs - 1);
            baseProgress += progInSeg * segFrac;
        }
        m_pathProgress = std::clamp(baseProgress, 0.0f, 1.0f);
    }
}

// --- EnemyWorldSample ---

EnemyWorldSample::EnemyWorldSample() {}

EntityHandle EnemyWorldSample::spawnEnemy(EnemyType type, const Vec2& startPos, const Vec2& velocity,
                                          float maxHp, float collisionRadius) {
    EntityHandle h{m_nextId, 1};
    ++m_nextId;
    auto enemy = std::make_unique<EnemySample>(h, type, startPos, velocity, maxHp, collisionRadius);
    m_enemies.push_back(std::move(enemy));
    return h;
}

bool EnemyWorldSample::removeEnemy(EntityHandle h) {
    auto it = std::find_if(m_enemies.begin(), m_enemies.end(),
        [h](const std::unique_ptr<EnemySample>& e) { return e->handle() == h; });
    if (it == m_enemies.end()) return false;
    m_enemies.erase(it);
    return true;
}

void EnemyWorldSample::tick(float dt) {
    for (auto& enemy : m_enemies) {
        enemy->updateStatusEffects(dt);
        enemy->tickMovement(dt);
    }
    // Remove dead enemies
    m_enemies.erase(
        std::remove_if(m_enemies.begin(), m_enemies.end(),
                       [](const std::unique_ptr<EnemySample>& e) { return !e->isAlive(); }),
        m_enemies.end()
    );
}

EnemySample* EnemyWorldSample::findEnemy(EntityHandle h) const {
    for (const auto& e : m_enemies) {
        if (e->handle() == h) return e.get();
    }
    return nullptr;
}

// IEnemyView
bool EnemyWorldSample::isAlive(EntityHandle h) const {
    auto* e = findEnemy(h);
    return e && e->isAlive();
}

std::optional<Vec2> EnemyWorldSample::positionOf(EntityHandle h) const {
    auto* e = findEnemy(h);
    if (!e || !e->isAlive()) return std::nullopt;
    return e->getPosition();
}

std::optional<Vec2> EnemyWorldSample::velocityOf(EntityHandle h) const {
    auto* e = findEnemy(h);
    if (!e || !e->isAlive()) return std::nullopt;
    return e->getVelocity();
}

std::optional<float> EnemyWorldSample::hpOf(EntityHandle h) const {
    auto* e = findEnemy(h);
    if (!e || !e->isAlive()) return std::nullopt;
    return e->getHP();
}

std::optional<float> EnemyWorldSample::pathProgressOf(EntityHandle h) const {
    auto* e = findEnemy(h);
    if (!e || !e->isAlive()) return std::nullopt;
    return e->getPathProgress();
}

std::optional<float> EnemyWorldSample::collisionRadiusOf(EntityHandle h) const {
    auto* e = findEnemy(h);
    if (!e || !e->isAlive()) return std::nullopt;
    return e->getCollisionRadius();
}

std::vector<EntityHandle> EnemyWorldSample::aliveEnemiesSnapshot() const {
    std::vector<EntityHandle> result;
    for (const auto& e : m_enemies) {
        if (e->isAlive()) result.push_back(e->handle());
    }
    return result;
}

// ICombatSink
bool EnemyWorldSample::applyHit(EntityHandle target, const HitPayload& hit) {
    auto* e = findEnemy(target);
    if (!e || !e->isAlive()) return false;
    e->applyHit(hit);
    return true;
}

const std::vector<std::unique_ptr<EnemySample>>& EnemyWorldSample::enemies() const {
    return m_enemies;
}

std::vector<std::unique_ptr<EnemySample>>& EnemyWorldSample::enemiesMutable() {
    return m_enemies;
}

} // namespace td
