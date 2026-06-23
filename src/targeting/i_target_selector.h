#pragma once

#include "i_enemy.h"
#include <optional>

namespace td {

class ITargetSelector {
public:
    virtual ~ITargetSelector() = default;
    virtual std::optional<EntityHandle> selectTarget(
        const Vec2& towerPos,
        float range,
        const IEnemyView& view) const = 0;
};

class FurthestAlongPathSelector final : public ITargetSelector {
public:
    std::optional<EntityHandle> selectTarget(
        const Vec2& towerPos,
        float range,
        const IEnemyView& view) const override;
};

class NearestSelector final : public ITargetSelector {
public:
    std::optional<EntityHandle> selectTarget(
        const Vec2& towerPos,
        float range,
        const IEnemyView& view) const override;
};

class WeakestSelector final : public ITargetSelector {
public:
    std::optional<EntityHandle> selectTarget(
        const Vec2& towerPos,
        float range,
        const IEnemyView& view) const override;
};

class StrongestSelector final : public ITargetSelector {
public:
    std::optional<EntityHandle> selectTarget(
        const Vec2& towerPos,
        float range,
        const IEnemyView& view) const override;
};

} // namespace td
