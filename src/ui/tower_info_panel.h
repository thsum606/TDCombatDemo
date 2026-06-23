#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include "combat_defines.h"
#include "tower.h"

namespace td {

class TowerInfoPanel : public QWidget {
    Q_OBJECT
public:
    explicit TowerInfoPanel(QWidget* parent = nullptr);

public slots:
    void showTowerInfo(const Tower* tower, int playerGold);
    void clearInfo();

signals:
    void upgradeRequested();
    void sellRequested();

private:
    QLabel* m_typeLabel;
    QLabel* m_levelLabel;
    QLabel* m_damageLabel;
    QLabel* m_rangeLabel;
    QLabel* m_upgradeCostLabel;
    QLabel* m_sellValueLabel;
    QPushButton* m_upgradeBtn;
    QPushButton* m_sellBtn;
    int m_towerIndex{-1};
};

} // namespace td
