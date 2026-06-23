#pragma once

#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include "combat_defines.h"

namespace td {

class TowerShop : public QWidget {
    Q_OBJECT
public:
    explicit TowerShop(QWidget* parent = nullptr);

signals:
    void towerSelected(TowerType type);
    void towerDeselected();

public slots:
    void setGold(int gold);
    void setSelectedType(TowerType type);
    void clearSelection();

private slots:
    void onArrowClicked();
    void onCannonClicked();
    void onSlowClicked();

private:
    void updateButtons();

    QPushButton* m_arrowBtn;
    QPushButton* m_cannonBtn;
    QPushButton* m_slowBtn;
    QLabel* m_goldLabel;
    int m_gold{0};
    TowerType m_selectedType{TowerType::Arrow};
    bool m_hasSelection{false};
};

} // namespace td
