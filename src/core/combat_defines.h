#pragma once

#include <cstdint>
#include <optional>
#include <vector>
#include <string>
#include <cmath>

namespace td {

struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

inline Vec2 operator+(const Vec2& a, const Vec2& b) { return Vec2{a.x + b.x, a.y + b.y}; }
inline Vec2 operator-(const Vec2& a, const Vec2& b) { return Vec2{a.x - b.x, a.y - b.y}; }
inline Vec2 operator*(const Vec2& a, float s) { return Vec2{a.x * s, a.y * s}; }
inline float dot(const Vec2& a, const Vec2& b) { return a.x * b.x + a.y * b.y; }
inline float lengthSq(const Vec2& v) { return v.x * v.x + v.y * v.y; }
inline float length(const Vec2& v) { return std::sqrt(lengthSq(v)); }
inline Vec2 normalize(const Vec2& v) {
    float l = length(v);
    if (l <= 1e-6f) return Vec2{0.0f, 0.0f};
    return Vec2{v.x / l, v.y / l};
}

struct EntityHandle {
    uint32_t id{0};
    uint32_t generation{0};
    bool valid() const { return id != 0; }
};
inline bool operator==(const EntityHandle& a, const EntityHandle& b) {
    return a.id == b.id && a.generation == b.generation;
}
inline bool operator!=(const EntityHandle& a, const EntityHandle& b) {
    return !(a == b);
}

enum class TowerType { Arrow, Cannon, Slow };
enum class EnemyType { Fast, Normal, Tank, Elite };
enum class DamageType { Physical, Explosive, Magic };
enum class TargetPriority { FurthestAlongPath, Nearest, WeakestHP, StrongestHP };
enum class StatusEffectType { Slow, Poison, Stun, Vulnerability };
enum class SlowStackPolicy { StrongestWinsRefreshDuration };
enum class PoisonStackPolicy { StackWithCapAndRefreshEachStack };
enum class StunStackPolicy { RefreshDurationNoIntensityStack };
enum class VulnerabilityStackPolicy { AdditiveWithCapAndRefresh };

struct DamageInfo {
    DamageType type{DamageType::Physical};
    float amount{0.0f};
};

struct SlowInfo {
    float slowPercent{0.0f};
    float durationSec{0.0f};
    SlowStackPolicy policy{SlowStackPolicy::StrongestWinsRefreshDuration};
};

struct PoisonInfo {
    float dps{0.0f};
    float durationSec{0.0f};
    float tickIntervalSec{0.5f};
    int maxStacks{5};
    PoisonStackPolicy policy{PoisonStackPolicy::StackWithCapAndRefreshEachStack};
};

struct StunInfo {
    float durationSec{0.0f};
    StunStackPolicy policy{StunStackPolicy::RefreshDurationNoIntensityStack};
};

struct VulnerabilityInfo {
    float extraDamageTakenPercent{0.0f};
    float durationSec{0.0f};
    float capPercent{0.6f};
    VulnerabilityStackPolicy policy{VulnerabilityStackPolicy::AdditiveWithCapAndRefresh};
};

struct HitPayload {
    DamageInfo damage;
    std::optional<SlowInfo> slow;
    std::optional<PoisonInfo> poison;
    std::optional<StunInfo> stun;
    std::optional<VulnerabilityInfo> vulnerability;
};

struct TowerStats {
    float damage{0.0f};
    float range{0.0f};
    float attackCooldown{1.0f};
    float splashRadius{0.0f};
    float slowPercent{0.0f};
    float slowDuration{0.0f};
};

} // namespace td
