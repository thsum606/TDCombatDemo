#pragma once

#include "combat_defines.h"
#include "i_enemy.h"
#include <vector>
#include <unordered_map>
#include <memory>
#include <algorithm>

namespace td {

class IStatusRuntimeContext {
public:
    virtual ~IStatusRuntimeContext() = default;
    virtual bool isAlive() const = 0;
    virtual void applyDirectDamage(float amount, DamageType type) = 0;
};

class IStatusHandler {
public:
    virtual ~IStatusHandler() = default;
    virtual StatusEffectType type() const = 0;
    virtual void apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) = 0;
    virtual void update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext& ctx) = 0;
    virtual float queryModifier(const std::vector<StatusEffect>& bucket) const = 0;
};

class SlowStatusHandler final : public IStatusHandler {
public:
    explicit SlowStatusHandler(float slowCap = 0.8f);
    StatusEffectType type() const override;
    void apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) override;
    void update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext& ctx) override;
    float queryModifier(const std::vector<StatusEffect>& bucket) const override;
private:
    float m_slowCap{0.8f};
};

class PoisonStatusHandler final : public IStatusHandler {
public:
    StatusEffectType type() const override;
    void apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) override;
    void update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext& ctx) override;
    float queryModifier(const std::vector<StatusEffect>& bucket) const override;
};

class StunStatusHandler final : public IStatusHandler {
public:
    StatusEffectType type() const override;
    void apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) override;
    void update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext& ctx) override;
    float queryModifier(const std::vector<StatusEffect>& bucket) const override;
};

class VulnerabilityStatusHandler final : public IStatusHandler {
public:
    explicit VulnerabilityStatusHandler(float cap = 0.6f);
    StatusEffectType type() const override;
    void apply(std::vector<StatusEffect>& bucket, const StatusEffect& incoming) override;
    void update(std::vector<StatusEffect>& bucket, float dt, IStatusRuntimeContext& ctx) override;
    float queryModifier(const std::vector<StatusEffect>& bucket) const override;
private:
    float m_cap{0.6f};
};

class StatusEffectManager {
public:
    StatusEffectManager();
    void registerHandler(std::unique_ptr<IStatusHandler> handler);
    void apply(const StatusEffect& effect);
    void update(float dt, IStatusRuntimeContext& ctx);
    void clear();
    float slowMultiplier() const;
    bool isStunned() const;
    float vulnerabilityBonus() const;
private:
    static void removeExpired(std::vector<StatusEffect>& bucket);
private:
    std::unordered_map<StatusEffectType, std::unique_ptr<IStatusHandler>> m_handlers;
    std::unordered_map<StatusEffectType, std::vector<StatusEffect>> m_buckets;
};

} // namespace td
