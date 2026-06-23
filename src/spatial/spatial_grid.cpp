#include "spatial_grid.h"

namespace td {

UniformGridSpatialIndex::UniformGridSpatialIndex(float cellSize)
    : m_cellSize(std::max(8.0f, cellSize)) {}

void UniformGridSpatialIndex::clear() {
    m_cells.clear();
}

GridCellKey UniformGridSpatialIndex::toCell(const Vec2& p) const {
    int cx = static_cast<int>(std::floor(p.x / m_cellSize));
    int cy = static_cast<int>(std::floor(p.y / m_cellSize));
    return GridCellKey{cx, cy};
}

void UniformGridSpatialIndex::insert(EntityHandle h, const Vec2& pos) {
    if (!h.valid()) return;
    m_cells[toCell(pos)].push_back(h);
}

std::vector<EntityHandle> UniformGridSpatialIndex::queryCircle(const Vec2& center, float radius) const {
    std::vector<EntityHandle> out;
    if (radius <= 0.0f || m_cells.empty()) return out;
    int minX = static_cast<int>(std::floor((center.x - radius) / m_cellSize));
    int maxX = static_cast<int>(std::floor((center.x + radius) / m_cellSize));
    int minY = static_cast<int>(std::floor((center.y - radius) / m_cellSize));
    int maxY = static_cast<int>(std::floor((center.y + radius) / m_cellSize));
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            auto it = m_cells.find(GridCellKey{x, y});
            if (it == m_cells.end()) continue;
            const auto& bucket = it->second;
            out.insert(out.end(), bucket.begin(), bucket.end());
        }
    }
    return out;
}

float UniformGridSpatialIndex::cellSize() const {
    return m_cellSize;
}

void UniformGridSpatialIndex::setCellSize(float v) {
    m_cellSize = std::max(8.0f, v);
}

} // namespace td
