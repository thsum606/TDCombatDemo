#include "tower_info_panel.h"

namespace td {

TowerInfoPanel::TowerInfoPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    auto* titleLabel = new QLabel(QString::fromUtf8("塔信息"), this);
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    m_typeLabel = new QLabel(this);
    m_levelLabel = new QLabel(this);
    m_damageLabel = new QLabel(this);
    m_rangeLabel = new QLabel(this);
    m_upgradeCostLabel = new QLabel(this);
    m_sellValueLabel = new QLabel(this);

    layout->addWidget(m_typeLabel);
    layout->addWidget(m_levelLabel);
    layout->addWidget(m_damageLabel);
    layout->addWidget(m_rangeLabel);
    layout->addWidget(m_upgradeCostLabel);
    layout->addWidget(m_sellValueLabel);

    m_upgradeBtn = new QPushButton(QString::fromUtf8("升级"), this);
    m_sellBtn = new QPushButton(QString::fromUtf8("出售"), this);

    layout->addWidget(m_upgradeBtn);
    layout->addWidget(m_sellBtn);
    layout->addStretch();

    connect(m_upgradeBtn, &QPushButton::clicked, this, &TowerInfoPanel::upgradeRequested);
    connect(m_sellBtn, &QPushButton::clicked, this, &TowerInfoPanel::sellRequested);

    clearInfo();
    setMinimumWidth(160);
}

void TowerInfoPanel::showTowerInfo(const Tower* tower, int playerGold) {
    if (!tower) {
        clearInfo();
        return;
    }

    TowerStats st = tower->model().stats();

    QString typeStr;
    switch (tower->towerType()) {
    case TowerType::Arrow: typeStr = QString::fromUtf8("箭塔"); break;
    case TowerType::Cannon: typeStr = QString::fromUtf8("炮塔"); break;
    case TowerType::Slow: typeStr = QString::fromUtf8("减速塔"); break;
    }

    m_typeLabel->setText(QString::fromUtf8("类型: %1").arg(typeStr));
    m_levelLabel->setText(QString::fromUtf8("等级: %1").arg(tower->level()));
    m_damageLabel->setText(QString::fromUtf8("伤害: %1").arg(static_cast<int>(st.damage)));
    m_rangeLabel->setText(QString::fromUtf8("射程: %1").arg(static_cast<int>(st.range)));

    int upCost = tower->model().upgradeCost();
    if (upCost >= 0) {
        m_upgradeCostLabel->setText(QString::fromUtf8("升级费用: %1G").arg(upCost));
        m_upgradeBtn->setEnabled(playerGold >= upCost);
        m_upgradeBtn->setVisible(true);
    } else {
        m_upgradeCostLabel->setText(QString::fromUtf8("已满级"));
        m_upgradeBtn->setEnabled(false);
        m_upgradeBtn->setVisible(true);
    }

    int sellVal = tower->model().sellValue();
    m_sellValueLabel->setText(QString::fromUtf8("出售返还: %1G").arg(sellVal));

    m_upgradeBtn->setVisible(true);
    m_sellBtn->setVisible(true);

    // Enable/disable upgrade based on gold
    if (upCost >= 0 && playerGold < upCost) {
        m_upgradeBtn->setEnabled(false);
    }
}

void TowerInfoPanel::clearInfo() {
    m_typeLabel->setText(QString::fromUtf8("类型: -"));
    m_levelLabel->setText(QString::fromUtf8("等级: -"));
    m_damageLabel->setText(QString::fromUtf8("伤害: -"));
    m_rangeLabel->setText(QString::fromUtf8("射程: -"));
    m_upgradeCostLabel->setText(QString::fromUtf8("升级费用: -"));
    m_sellValueLabel->setText(QString::fromUtf8("出售返还: -"));
    m_upgradeBtn->setVisible(false);
    m_sellBtn->setVisible(false);
}

} // namespace td
