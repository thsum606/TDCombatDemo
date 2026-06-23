#pragma once

#include "i_enemy.h"
#include <unordered_map>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>

namespace td {

struct GridCellKey {
    int x{0};
    int y{0};
    bool operator==(const GridCellKey& rhs) const {
        return x == rhs.x && y == rhs.y;
    }
};

struct GridCellKeyHash {
    std::size_t operator()(const GridCellKey& k) const noexcept {
        uint64_t ux = static_cast<uint32_t>(k.x);
        uint64_t uy = static_cast<uint32_t>(k.y);
        return static_cast<std::size_t>((ux * 73856093u) ^ (uy * 19349663u));
    }
};

class ISpatialIndex {
public:
    virtual ~ISpatialIndex() = default;
    virtual void clear() = 0;
    virtual void insert(EntityHandle h, const Vec2& pos) = 0;
    virtual std::vector<EntityHandle> queryCircle(const Vec2& center, float radius) const = 0;
};

class UniformGridSpatialIndex final : public ISpatialIndex {
public:
    explicit UniformGridSpatialIndex(float cellSize = 96.0f);
    void clear() override;
    void insert(EntityHandle h, const Vec2& pos) override;
    std::vector<EntityHandle> queryCircle(const Vec2& center, float radius) const override;
    float cellSize() const;
    void setCellSize(float v);
private:
    GridCellKey toCell(const Vec2& p) const;
private:
    float m_cellSize{96.0f};
    std::unordered_map<GridCellKey, std::vector<EntityHandle>, GridCellKeyHash> m_cells;
};

} // namespace td
