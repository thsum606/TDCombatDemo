#include "i_target_provider.h"

namespace td {

TargetingPipeline::TargetingPipeline(std::shared_ptr<ITargetSelector> selector)
    : m_selector(std::move(selector)) {}

void TargetingPipeline::setSelector(std::shared_ptr<ITargetSelector> selector) {
    m_selector = std::move(selector);
}

} // namespace td
