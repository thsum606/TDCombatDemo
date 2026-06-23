#include "status_effect.h"

namespace td {

static void decayAndCleanup(std::vector<StatusEffect>& bucket, float dt) {
    for (auto& e : bucket) {
        e.remainingSec -= dt;
    }
    bucket.erase(
        std::remove_if(bucket.begin(), bucket.end(),
                       [](const StatusEffect& e) { return e.remainingSec <= 0.0f; }),
        bucket.end()
    );
}

// SlowStatusHandler
SlowStatusHandler::SlowStatusHandler(float slowCap) : m_slowCap(std::clamp(slowCap, 0.0f, 0.95f)) {}
StatusEffectType SlowStatusHandler::type() const { return StatusEffectType::Slow; }
void SlowStatusHandler::apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) {
    if (incoming.durationSec <= 0.0f) return;
    StatusEffect in = incoming;
    in.magnitude = std::clamp(in.magnitude, 0.0f, m_slowCap);
    in.remainingSec = in.durationSec;
    for (auto& e : bucket) {
        if (e.sourceId == in.sourceId) {
            e.magnitude = std::max(e.magnitude, in.magnitude);
            e.durationSec = std::max(e.durationSec, in.durationSec);
            e.remainingSec = std::max(e.remainingSec, in.remainingSec);
            return;
        }
    }
    bucket.push_back(in);
}
void SlowStatusHandler::update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext&) {
    if (dt <= 0.0f) return;
    decayAndCleanup(bucket, dt);
}
float SlowStatusHandler::queryModifier(const std::vector<StatusEffect>& bucket) const {
    float strongest = 0.0f;
    for (const auto& e : bucket) {
        if (e.remainingSec > 0.0f) strongest = std::max(strongest, e.magnitude);
    }
    strongest = std::clamp(strongest, 0.0f, m_slowCap);
    return 1.0f - strongest;
}

// PoisonStatusHandler
StatusEffectType PoisonStatusHandler::type() const { return StatusEffectType::Poison; }
void PoisonStatusHandler::apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) {
    if (incoming.durationSec <= 0.0f || incoming.tickIntervalSec <= 0.0f || incoming.magnitude <= 0.0f) return;
    StatusEffect in = incoming;
    in.remainingSec = in.durationSec;
    for (auto& e : bucket) {
        if (e.sourceId == in.sourceId) {
            e.stacks = std::min(e.maxStacks, e.stacks + 1);
            e.remainingSec = std::max(e.remainingSec, in.remainingSec);
            e.magnitude = std::max(e.magnitude, in.magnitude);
            e.tickIntervalSec = in.tickIntervalSec;
            return;
        }
    }
    bucket.push_back(in);
}
void PoisonStatusHandler::update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext& ctx) {
    if (dt <= 0.0f) return;
    for (auto& e : bucket) {
        e.remainingSec -= dt;
        e.tickAccumulatorSec += dt;
        if (!ctx.isAlive()) continue;
        while (e.remainingSec > 0.0f && e.tickAccumulatorSec >= e.tickIntervalSec) {
            e.tickAccumulatorSec -= e.tickIntervalSec;
            float damage = e.magnitude * static_cast<float>(std::max(1, e.stacks)) * e.tickIntervalSec;
            ctx.applyDirectDamage(damage, DamageType::Magic);
        }
    }
    bucket.erase(
        std::remove_if(bucket.begin(), bucket.end(),
                       [](const StatusEffect& e){ return e.remainingSec <= 0.0f; }),
        bucket.end()
    );
}
float PoisonStatusHandler::queryModifier(const std::vector<StatusEffect>&) const { return 1.0f; }

// StunStatusHandler
StatusEffectType StunStatusHandler::type() const { return StatusEffectType::Stun; }
void StunStatusHandler::apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) {
    if (incoming.durationSec <= 0.0f) return;
    StatusEffect in = incoming;
    in.remainingSec = in.durationSec;
    if (bucket.empty()) {
        bucket.push_back(in);
        return;
    }
    bucket[0].remainingSec = std::max(bucket[0].remainingSec, in.remainingSec);
    bucket[0].durationSec = std::max(bucket[0].durationSec, in.durationSec);
}
void StunStatusHandler::update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext&) {
    if (dt <= 0.0f) return;
    decayAndCleanup(bucket, dt);
}
float StunStatusHandler::queryModifier(const std::vector<StatusEffect>& bucket) const {
    for (const auto& e : bucket) {
        if (e.remainingSec > 0.0f) return 0.0f;
    }
    return 1.0f;
}

// VulnerabilityStatusHandler
VulnerabilityStatusHandler::VulnerabilityStatusHandler(float cap) : m_cap(std::clamp(cap, 0.0f, 5.0f)) {}
StatusEffectType VulnerabilityStatusHandler::type() const { return StatusEffectType::Vulnerability; }
void VulnerabilityStatusHandler::apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) {
    if (incoming.durationSec <= 0.0f) return;
    StatusEffect in = incoming;
    in.remainingSec = in.durationSec;
    in.magnitude = std::max(0.0f, in.magnitude);
    for (auto& e : bucket) {
        if (e.sourceId == in.sourceId) {
            e.magnitude = std::max(e.magnitude, in.magnitude);
            e.remainingSec = std::max(e.remainingSec, in.remainingSec);
            e.durationSec = std::max(e.durationSec, in.durationSec);
            return;
        }
    }
    bucket.push_back(in);
}
void VulnerabilityStatusHandler::update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext&) {
    if (dt <= 0.0f) return;
    decayAndCleanup(bucket, dt);
}
float VulnerabilityStatusHandler::queryModifier(const std::vector<StatusEffect>& bucket) const {
    float total = 0.0f;
    for (const auto& e : bucket) {
        if (e.remainingSec > 0.0f) total += e.magnitude;
    }
    return std::clamp(total, 0.0f, m_cap);
}

// StatusEffectManager
StatusEffectManager::StatusEffectManager() {
    registerHandler(std::make_unique<SlowStatusHandler>(0.8f));
    registerHandler(std::make_unique<PoisonStatusHandler>());
    registerHandler(std::make_unique<StunStatusHandler>());
    registerHandler(std::make_unique<VulnerabilityStatusHandler>(0.6f));
}
void StatusEffectManager::registerHandler(std::unique_ptr<IStatusHandler> handler) {
    if (!handler) return;
    StatusEffectType t = handler->type();
    m_handlers[t] = std::move(handler);
    if (m_buckets.find(t) == m_buckets.end()) {
        m_buckets[t] = {};
    }
}
void StatusEffectManager::apply(const StatusEffect& effect) {
    auto it = m_handlers.find(effect.type);
    if (it == m_handlers.end()) return;
    it->second->apply(m_buckets[effect.type], effect);
}
void StatusEffectManager::update(float dt, IStatusRuntimeContext& ctx) {
    if (dt <= 0.0f) return;
    for (auto& kv : m_handlers) {
        StatusEffectType t = kv.first;
        kv.second->update(m_buckets[t], dt, ctx);
    }
}
void StatusEffectManager::clear() {
    for (auto& kv : m_buckets) {
        kv.second.clear();
    }
}
float StatusEffectManager::slowMultiplier() const {
    auto itH = m_handlers.find(StatusEffectType::Slow);
    auto itB = m_buckets.find(StatusEffectType::Slow);
    if (itH == m_handlers.end() || itB == m_buckets.end()) return 1.0f;
    return itH->second->queryModifier(itB->second);
}
bool StatusEffectManager::isStunned() const {
    auto itH = m_handlers.find(StatusEffectType::Stun);
    auto itB = m_buckets.find(StatusEffectType::Stun);
    if (itH == m_handlers.end() || itB == m_buckets.end()) return false;
    return itH->second->queryModifier(itB->second) == 0.0f;
}
float StatusEffectManager::vulnerabilityBonus() const {
    auto itH = m_handlers.find(StatusEffectType::Vulnerability);
    auto itB = m_buckets.find(StatusEffectType::Vulnerability);
    if (itH == m_handlers.end() || itB == m_buckets.end()) return 0.0f;
    return itH->second->queryModifier(itB->second);
}
void StatusEffectManager::removeExpired(std::vector<StatusEffect>& bucket) {
    bucket.erase(
        std::remove_if(bucket.begin(), bucket.end(),
                       [](const StatusEffect& e){ return e.remainingSec <= 0.0f; }),
        bucket.end()
    );
}

} // namespace td
