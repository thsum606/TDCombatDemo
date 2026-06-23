#include "i_target_selector.h"
#include <limits>

namespace td {

static bool inRange(const Vec2& towerPos, float range, const std::optional<Vec2>& posOpt) {
    if (!posOpt.has_value() || range <= 0.0f) return false;
    Vec2 d = *posOpt - towerPos;
    return lengthSq(d) <= range * range;
}

std::optional<EntityHandle> FurthestAlongPathSelector::selectTarget(
    const Vec2& towerPos, float range, const IEnemyView& view) const
{
    auto enemies = view.aliveEnemiesSnapshot();
    std::optional<EntityHandle> best;
    float bestProgress = -std::numeric_limits<float>::infinity();
    for (const auto& h : enemies) {
        if (!h.valid() || !view.isAlive(h)) continue;
        if (!inRange(towerPos, range, view.positionOf(h))) continue;
        auto p = view.pathProgressOf(h);
        if (!p.has_value()) continue;
        if (*p > bestProgress) {
            bestProgress = *p;
            best = h;
        }
    }
    return best;
}

std::optional<EntityHandle> NearestSelector::selectTarget(
    const Vec2& towerPos, float range, const IEnemyView& view) const
{
    auto enemies = view.aliveEnemiesSnapshot();
    std::optional<EntityHandle> best;
    float bestD2 = std::numeric_limits<float>::infinity();
    for (const auto& h : enemies) {
        if (!h.valid() || !view.isAlive(h)) continue;
        auto pos = view.positionOf(h);
        if (!inRange(towerPos, range, pos)) continue;
        float d2 = lengthSq(*pos - towerPos);
        if (d2 < bestD2) {
            bestD2 = d2;
            best = h;
        }
    }
    return best;
}

std::optional<EntityHandle> WeakestSelector::selectTarget(
    const Vec2& towerPos, float range, const IEnemyView& view) const
{
    auto enemies = view.aliveEnemiesSnapshot();
    std::optional<EntityHandle> best;
    float bestHp = std::numeric_limits<float>::infinity();
    for (const auto& h : enemies) {
        if (!h.valid() || !view.isAlive(h)) continue;
        if (!inRange(towerPos, range, view.positionOf(h))) continue;
        auto hp = view.hpOf(h);
        if (!hp.has_value() || *hp <= 0.0f) continue;
        if (*hp < bestHp) {
            bestHp = *hp;
            best = h;
        }
    }
    return best;
}

std::optional<EntityHandle> StrongestSelector::selectTarget(
    const Vec2& towerPos, float range, const IEnemyView& view) const
{
    auto enemies = view.aliveEnemiesSnapshot();
    std::optional<EntityHandle> best;
    float bestHp = -std::numeric_limits<float>::infinity();
    for (const auto& h : enemies) {
        if (!h.valid() || !view.isAlive(h)) continue;
        if (!inRange(towerPos, range, view.positionOf(h))) continue;
        auto hp = view.hpOf(h);
        if (!hp.has_value() || *hp <= 0.0f) continue;
        if (*hp > bestHp) {
            bestHp = *hp;
            best = h;
        }
    }
    return best;
}

} // namespace td
