#include "tower_shop.h"
#include "tower.h"
#include <QHBoxLayout>

namespace td {

TowerShop::TowerShop(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    auto* titleLabel = new QLabel(QString::fromUtf8("塔购买栏"), this);
    titleLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(titleLabel);

    m_arrowBtn = new QPushButton(QString::fromUtf8("箭塔 (50G)"), this);
    m_cannonBtn = new QPushButton(QString::fromUtf8("炮塔 (80G)"), this);
    m_slowBtn = new QPushButton(QString::fromUtf8("减速塔 (60G)"), this);

    layout->addWidget(m_arrowBtn);
    layout->addWidget(m_cannonBtn);
    layout->addWidget(m_slowBtn);

    m_goldLabel = new QLabel(QString::fromUtf8("金币: 0"), this);
    m_goldLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_goldLabel);

    layout->addStretch();

    connect(m_arrowBtn, &QPushButton::clicked, this, &TowerShop::onArrowClicked);
    connect(m_cannonBtn, &QPushButton::clicked, this, &TowerShop::onCannonClicked);
    connect(m_slowBtn, &QPushButton::clicked, this, &TowerShop::onSlowClicked);

    setMinimumWidth(140);
}

void TowerShop::setGold(int gold) {
    m_gold = gold;
    m_goldLabel->setText(QString::fromUtf8("金币: %1").arg(gold));
    updateButtons();
}

void TowerShop::setSelectedType(TowerType type) {
    m_selectedType = type;
    m_hasSelection = true;
    updateButtons();
}

void TowerShop::clearSelection() {
    m_hasSelection = false;
    updateButtons();
}

void TowerShop::onArrowClicked() {
    if (m_hasSelection && m_selectedType == TowerType::Arrow) {
        clearSelection();
        emit towerDeselected();
    } else {
        setSelectedType(TowerType::Arrow);
        emit towerSelected(TowerType::Arrow);
    }
}

void TowerShop::onCannonClicked() {
    if (m_hasSelection && m_selectedType == TowerType::Cannon) {
        clearSelection();
        emit towerDeselected();
    } else {
        setSelectedType(TowerType::Cannon);
        emit towerSelected(TowerType::Cannon);
    }
}

void TowerShop::onSlowClicked() {
    if (m_hasSelection && m_selectedType == TowerType::Slow) {
        clearSelection();
        emit towerDeselected();
    } else {
        setSelectedType(TowerType::Slow);
        emit towerSelected(TowerType::Slow);
    }
}

void TowerShop::updateButtons() {
    int arrowCost = makeTowerModel(TowerType::Arrow, 1).baseCost;
    int cannonCost = makeTowerModel(TowerType::Cannon, 1).baseCost;
    int slowCost = makeTowerModel(TowerType::Slow, 1).baseCost;

    m_arrowBtn->setEnabled(m_gold >= arrowCost);
    m_cannonBtn->setEnabled(m_gold >= cannonCost);
    m_slowBtn->setEnabled(m_gold >= slowCost);

    QString arrowStyle = (m_hasSelection && m_selectedType == TowerType::Arrow)
        ? "background-color: #4a90d9;" : "";
    QString cannonStyle = (m_hasSelection && m_selectedType == TowerType::Cannon)
        ? "background-color: #4a90d9;" : "";
    QString slowStyle = (m_hasSelection && m_selectedType == TowerType::Slow)
        ? "background-color: #4a90d9;" : "";

    m_arrowBtn->setStyleSheet(arrowStyle);
    m_cannonBtn->setStyleSheet(cannonStyle);
    m_slowBtn->setStyleSheet(slowStyle);
}

} // namespace td
