#pragma once

#include "i_target_selector.h"
#include <memory>
#include <vector>

namespace td {

class TargetingPipeline {
public:
    explicit TargetingPipeline(std::shared_ptr<ITargetSelector> selector);
    void setSelector(std::shared_ptr<ITargetSelector> selector);

    template<typename FireFunc>
    bool acquireValidateAndFire(
        const Vec2& towerPos,
        float range,
        const IEnemyView& view,
        FireFunc&& fireFunc,
        int maxRetargetTries = 2) const
    {
        if (!m_selector) return false;
        for (int i = 0; i < maxRetargetTries; ++i) {
            auto target = m_selector->selectTarget(towerPos, range, view);
            if (!target.has_value()) return false;
            if (!target->valid()) continue;
            if (!view.isAlive(*target)) continue;
            auto pos = view.positionOf(*target);
            if (!pos.has_value()) continue;
            if (lengthSq(*pos - towerPos) > range * range) continue;
            fireFunc(*target);
            return true;
        }
        return false;
    }

private:
    std::shared_ptr<ITargetSelector> m_selector;
};

} // namespace td
