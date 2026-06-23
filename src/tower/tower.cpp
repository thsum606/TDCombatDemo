#include "tower.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include "../audio/AudioManager.h"

namespace td {

// --- TowerModel ---

TowerStats TowerModel::stats() const {
    TowerStats s;
    float levelMult = 1.0f + static_cast<float>(level - 1) * 0.5f;
    s.damage = baseDamage * levelMult;
    s.range = baseRange * (1.0f + static_cast<float>(level - 1) * 0.15f);
    s.attackCooldown = baseCooldown / (1.0f + static_cast<float>(level - 1) * 0.1f);
    s.splashRadius = splashRadius * (1.0f + static_cast<float>(level - 1) * 0.2f);
    s.slowPercent = slowPercent * (1.0f + static_cast<float>(level - 1) * 0.2f);
    s.slowDuration = slowDuration * (1.0f + static_cast<float>(level - 1) * 0.15f);
    return s;
}

int TowerModel::upgradeCost() const {
    if (level >= maxLevel) return -1;
    return baseCost * (level + 1) / 2;
}

// 移除sellValue内音效，const函数不处理音频
int TowerModel::sellValue() const {
    int totalCost = baseCost;
    for (int i = 2; i <= level; ++i) {
        totalCost += baseCost * i / 2;
    }
    return totalCost / 2;
}

TowerModel makeTowerModel(TowerType type, int level) {
    TowerModel m;
    m.type = type;
    m.level = std::max(1, std::min(level, 3));
    m.maxLevel = 3;

    switch (type) {
    case TowerType::Arrow:
        m.baseDamage = 25.0f;
        m.baseRange = 150.0f;
        m.baseCooldown = 0.8f;
        m.splashRadius = 0.0f;
        m.slowPercent = 0.0f;
        m.slowDuration = 0.0f;
        m.baseCost = 50;
        break;
    case TowerType::Cannon:
        m.baseDamage = 40.0f;
        m.baseRange = 120.0f;
        m.baseCooldown = 1.5f;
        m.splashRadius = 60.0f;
        m.slowPercent = 0.0f;
        m.slowDuration = 0.0f;
        m.baseCost = 80;
        break;
    case TowerType::Slow:
        m.baseDamage = 10.0f;
        m.baseRange = 130.0f;
        m.baseCooldown = 1.0f;
        m.splashRadius = 0.0f;
        m.slowPercent = 0.5f;
        m.slowDuration = 2.0f;
        m.baseCost = 60;
        break;
    }
    return m;
}

// --- Tower ---

Tower::Tower(const Vec2& pos, const TowerModel& model)
    : m_pos(pos),
      m_model(model),
      m_pipeline(std::make_shared<FurthestAlongPathSelector>()) {}

bool Tower::tryUpgrade(int& playerGold) {
    int cost = m_model.upgradeCost();
    if (cost < 0) return false;
    if (playerGold < cost) return false;
    playerGold -= cost;
    m_model.level++;
    // 升级成功播放音效
    td::AudioManager::instance().playSFX("sfx_tower_upgrade.wav");
    return true;
}

void Tower::fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets) {
    // Base implementation: single-target physical damage bullet
    HitPayload payload;
    payload.damage.type = DamageType::Physical;
    payload.damage.amount = m_model.stats().damage;
    outBullets.push_back(std::make_unique<InterceptBullet>(m_pos, target, payload));

    auto& audio = td::AudioManager::instance();
    switch(m_model.type)
    {
    case TowerType::Arrow:
        audio.playSFX("sfx_shoot_arrow.wav");
        break;
    case TowerType::Cannon:
        audio.playSFX("sfx_shoot_cannon.wav");
        break;
    case TowerType::Slow:
        audio.playSFX("sfx_shoot_slow.wav");
        break;
    }
}

void Tower::update(float dt, const IEnemyView& view, std::vector<std::unique_ptr<Bullet>>& outBullets) {
    if (dt <= 0.0f) return;
    m_timeSinceLastAttack += dt;
    const TowerStats st = m_model.stats();

    // FIXED: only consume cooldown when a shot is actually fired
    while (m_timeSinceLastAttack >= st.attackCooldown) {
        bool fired = m_pipeline.acquireValidateAndFire(
            m_pos, st.range, view,
            [this, &outBullets](EntityHandle h) {
                fireAt(h, outBullets);
            }, 2);
        if (fired) {
            m_timeSinceLastAttack -= st.attackCooldown;
        } else {
            break;
        }
    }
    // 删除了每帧重复播放的升级音效
}

// --- ArrowTower ---

ArrowTower::ArrowTower(const Vec2& pos, int level)
    : Tower(pos, makeTowerModel(TowerType::Arrow, level)) {}

void ArrowTower::fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets) {
    TowerStats st = m_model.stats();
    HitPayload payload;
    payload.damage.type = DamageType::Physical;
    payload.damage.amount = st.damage;
    outBullets.push_back(std::make_unique<InterceptBullet>(m_pos, target, payload));
    td::AudioManager::instance().playSFX("sfx_shoot_arrow.wav");
}

// --- CannonTower ---

CannonTower::CannonTower(const Vec2& pos, int level, const ISpatialIndex* spatial)
    : Tower(pos, makeTowerModel(TowerType::Cannon, level)),
      m_spatial(spatial) {}

void CannonTower::fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets) {
    TowerStats st = m_model.stats();
    HitPayload directPayload;
    directPayload.damage.type = DamageType::Explosive;
    directPayload.damage.amount = st.damage;

    HitPayload splashPayload;
    splashPayload.damage.type = DamageType::Explosive;
    splashPayload.damage.amount = st.damage * 0.5f;

    outBullets.push_back(std::make_unique<SplashBullet>(
        m_pos, target, directPayload, splashPayload,
        m_spatial, st.splashRadius, BulletSteeringMode::Homing));
    td::AudioManager::instance().playSFX("sfx_shoot_cannon.wav");
}

// --- SlowTower ---

SlowTower::SlowTower(const Vec2& pos, int level)
    : Tower(pos, makeTowerModel(TowerType::Slow, level)) {}

void SlowTower::fireAt(EntityHandle target, std::vector<std::unique_ptr<Bullet>>& outBullets) {
    TowerStats st = m_model.stats();
    HitPayload payload;
    payload.damage.type = DamageType::Magic;
    payload.damage.amount = st.damage;
    payload.slow = SlowInfo{st.slowPercent, st.slowDuration, SlowStackPolicy::StrongestWinsRefreshDuration};
    outBullets.push_back(std::make_unique<SlowBullet>(m_pos, target, payload));
    td::AudioManager::instance().playSFX("sfx_shoot_slow.wav");
}

} // namespace td
