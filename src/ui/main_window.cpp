#include "main_window.h"
#include <QGraphicsEllipseItem>
#include <QGraphicsRectItem>
#include <QMessageBox>
#include <QRandomGenerator>
#include <QMouseEvent>
#include <QEvent>
#include <QPolygonF>
#include <cmath>
#include <algorithm>

namespace td {

// Helper: Map scene position to world coordinates (simple 1:1 for now)
static Vec2 sceneToWorld(const QPointF& pt) {
    return Vec2{static_cast<float>(pt.x()), static_cast<float>(pt.y())};
}

static QPointF worldToScene(const Vec2& v) {
    return QPointF(v.x, v.y);
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(QString::fromUtf8("塔防小游戏 - TD Defense"));
    setFixedSize(960, 680);  // Fixed window size — no resizing
    setupUI();

    // ============ 新增：音频管理器初始化 ============
    m_audioMgr = &AudioManager::instance();
    // 替换为你的背景音乐文件路径
    m_audioMgr->playBGM("res/bgm.mp3");
    m_audioMgr->setBGMVolume(0.8f);

    // ============ 新增：创建设置弹窗 ============
    m_settingDlg = new SettingsDialog(this);
    // 绑定设置窗口信号
    connect(m_settingDlg, &SettingsDialog::volumeChanged,
            this, &MainWindow::onVolumeChanged);
    connect(m_settingDlg, &SettingsDialog::levelSelected,
            this, &MainWindow::onLevelSwitch);
    connect(m_settingDlg, &SettingsDialog::restartGame,
            this, &MainWindow::onGameRestart);

    // Initialize level data
    initLevels();

    // Timer at ~60 FPS
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::gameLoop);
    m_timer->start(16);

    // Load first level
    loadLevel(0);
    QTimer::singleShot(500, this, &MainWindow::startNextWave);
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI() {
    auto* centralWidget = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(centralWidget);

    // Graphics view
    m_scene = new QGraphicsScene(this);
    m_scene->setSceneRect(0, 0, 700, 600);
    m_view = new QGraphicsView(m_scene, this);
    m_view->setMinimumSize(700, 600);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setMouseTracking(true);
    m_view->viewport()->installEventFilter(this);

    mainLayout->addWidget(m_view);

    // Right panel — fixed width
    auto* rightPanel = new QWidget(this);
    rightPanel->setFixedWidth(220);
    auto* rightLayout = new QVBoxLayout(rightPanel);

    // HUD
    m_levelLabel = new QLabel(QString::fromUtf8("关卡: -"), this);
    m_goldLabel = new QLabel(QString::fromUtf8("金币: 200"), this);
    m_livesLabel = new QLabel(QString::fromUtf8("生命: 20"), this);
    m_waveLabel = new QLabel(QString::fromUtf8("波次: 0"), this);
    m_statusLabel = new QLabel(QString::fromUtf8("状态: 准备中"), this);
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setFixedWidth(200);

    rightLayout->addWidget(m_levelLabel);
    rightLayout->addWidget(m_goldLabel);
    rightLayout->addWidget(m_livesLabel);
    rightLayout->addWidget(m_waveLabel);
    rightLayout->addWidget(m_statusLabel);

    // Tower shop
    m_shop = new TowerShop(this);
    rightLayout->addWidget(m_shop);

    // Tower info panel
    m_infoPanel = new TowerInfoPanel(this);
    rightLayout->addWidget(m_infoPanel);

    // Control buttons
    m_pauseBtn = new QPushButton(QString::fromUtf8("暂停"), this);
    m_speedBtn = new QPushButton(QString::fromUtf8("加速"), this);
    // ============ 新增：设置按钮 ============
    QPushButton* btnSetting = new QPushButton(QString::fromUtf8("游戏设置"), this);
    connect(btnSetting, &QPushButton::clicked, this, [this](){
        m_settingDlg->show();
    });

    rightLayout->addWidget(m_pauseBtn);
    rightLayout->addWidget(m_speedBtn);
    rightLayout->addWidget(btnSetting);
    rightLayout->addStretch();

    mainLayout->addWidget(rightPanel);
    setCentralWidget(centralWidget);

    // Connections
    connect(m_shop, &TowerShop::towerSelected, this, &MainWindow::onTowerSelected);
    connect(m_shop, &TowerShop::towerDeselected, this, &MainWindow::onTowerDeselected);
    connect(m_infoPanel, &TowerInfoPanel::upgradeRequested, this, &MainWindow::onUpgradeRequested);
    connect(m_infoPanel, &TowerInfoPanel::sellRequested, this, &MainWindow::onSellRequested);
    connect(m_pauseBtn, &QPushButton::clicked, this, &MainWindow::onPauseToggled);
    connect(m_speedBtn, &QPushButton::clicked, this, &MainWindow::onSpeedToggled);

    m_view->installEventFilter(this);
}

bool MainWindow::eventFilter(QObject* obj, QEvent* event) {
    if (obj == m_view && event->type() == QEvent::MouseButtonPress) {
        auto* me = static_cast<QMouseEvent*>(event);
        if (me->button() == Qt::LeftButton) {
            QPointF scenePos = m_view->mapToScene(me->pos());
            onSceneClicked(scenePos);
            return true;
        }
    }
    if (obj == m_view && event->type() == QEvent::MouseMove) {
        auto* me = static_cast<QMouseEvent*>(event);
        m_mouseScenePos = m_view->mapToScene(me->pos());
        m_mouseOnScene = true;
    }
    if (obj == m_view && event->type() == QEvent::Leave) {
        m_mouseOnScene = false;
    }
    return QMainWindow::eventFilter(obj, event);
}

void MainWindow::gameLoop() {
    if (m_gameOver) return;

    float dt = 0.016f * m_gameSpeed;

    if (!m_paused) {
    // ---- Wave spawning logic ----
    if (m_betweenWaves) {
        m_waveDelayTimer += dt;
        if (m_waveDelayTimer >= m_waveDelayDuration) {
            m_betweenWaves = false;
            startNextWave();
        }
    }

    // Preparation countdown before first enemy spawns
    if (m_waveInProgress && m_prepTimer > 0.0f) {
        m_prepTimer -= dt;
        if (m_prepTimer <= 0.0f) {
            m_prepTimer = 0.0f;
            m_statusLabel->setText(QString::fromUtf8("状态: 敌人来了!"));
        }
    }

    if (m_waveInProgress && m_prepTimer <= 0.0f &&
        m_enemiesSpawnedInWave < m_enemiesToSpawnInWave) {
        m_waveSpawnTimer += dt;
        while (m_waveSpawnTimer >= m_spawnInterval &&
               m_enemiesSpawnedInWave < m_enemiesToSpawnInWave) {
            m_waveSpawnTimer -= m_spawnInterval;

            LevelData lv = currentLevelData();
            if (lv.waypoints.empty()) continue;
            Vec2 startPos = lv.waypoints.front();

            QRandomGenerator* rng = QRandomGenerator::global();
            int wave = m_currentWave;
            EnemyType type;

            // Each level introduces harder enemy types
            if (lv.levelNumber == 1) {
                // Level 1: only Fast & Normal
                type = (rng->bounded(2) == 0) ? EnemyType::Fast : EnemyType::Normal;
            } else if (lv.levelNumber == 2) {
                // Level 2: adds Tank
                int roll = rng->bounded(3);
                type = (roll == 0) ? EnemyType::Fast : (roll == 1) ? EnemyType::Normal : EnemyType::Tank;
            } else {
                // Level 3: adds Elite (appears from wave 3+)
                if (wave >= 3 && rng->bounded(4) == 0)
                    type = EnemyType::Elite;
                else {
                    int roll = rng->bounded(3);
                    type = (roll == 0) ? EnemyType::Fast : (roll == 1) ? EnemyType::Normal : EnemyType::Tank;
                }
            }

            float baseSpeed = 60.0f;
            float baseHp = 100.0f;
            float radius = 10.0f;

            switch (type) {
            case EnemyType::Fast:
                baseSpeed = 120.0f; baseHp = 50.0f; radius = 8.0f;
                break;
            case EnemyType::Normal:
                baseSpeed = 70.0f; baseHp = 100.0f; radius = 10.0f;
                break;
            case EnemyType::Tank:
                baseSpeed = 40.0f; baseHp = 250.0f; radius = 14.0f;
                break;
            case EnemyType::Elite:
                baseSpeed = 55.0f; baseHp = 500.0f; radius = 16.0f;
                break;
            }

            float waveScale = 1.0f + (wave - 1) * 0.25f;
            float speed = baseSpeed * lv.enemySpeedMult * (1.0f + (wave - 1) * 0.06f);
            float hp = baseHp * lv.enemyHpMult * waveScale;

            // Direction vector for spawning: toward first waypoint
            Vec2 dir{1.0f, 0.0f};
            if (lv.waypoints.size() >= 2) {
                dir = normalize(lv.waypoints[1] - lv.waypoints[0]);
            }
            Vec2 velocity{dir.x * speed, dir.y * speed};

            m_enemyWorld.spawnEnemy(type, startPos, velocity, hp, radius);
            // Set waypoints on the spawned enemy (last in list)
            auto& enemies = m_enemyWorld.enemiesMutable();
            if (!enemies.empty()) {
                enemies.back()->setWaypoints(lv.waypoints);
            }
            m_enemiesSpawnedInWave++;
        }
    }

    // ---- Passive gold income (every 1 sec) ----
    m_goldTimer += dt;
    if (m_goldTimer >= 1.0f) {
        m_goldTimer -= 1.0f;
        m_combat.addGold(3);  // 3 gold/sec
    }

    // ---- Count alive enemies before tick ----
    int aliveBefore = static_cast<int>(m_enemyWorld.aliveEnemiesSnapshot().size());

    // ---- Update enemy world ----
    m_enemyWorld.tick(dt);

    // ---- Gold reward for kills ----
    int aliveAfter = static_cast<int>(m_enemyWorld.aliveEnemiesSnapshot().size());
    int killedCount = aliveBefore - aliveAfter;
    if (killedCount > 0) {
        m_combat.addGold(killedCount * 10);
    }

    // ---- Rebuild spatial index ----
    m_spatialIndex.clear();
    for (const auto& enemy : m_enemyWorld.enemies()) {
        if (enemy->isAlive()) {
            m_spatialIndex.insert(enemy->handle(), enemy->getPosition());
        }
    }

    // ---- Update towers and bullets ----
    std::vector<std::unique_ptr<Bullet>> newBullets;
    m_combat.update(dt, m_enemyWorld, newBullets);
    for (auto& b : newBullets) {
        m_bullets.push_back(std::move(b));
    }
    updateBullets(dt);

    // ---- Check leakers (enemies that reached end) ----
    int leakers = 0;
    auto& enemies = m_enemyWorld.enemiesMutable();
    enemies.erase(
        std::remove_if(enemies.begin(), enemies.end(),
            [this, &leakers](const std::unique_ptr<EnemySample>& e) {
                if (e->hasReachedEnd()) {
                    m_lives--;
                    leakers++;
                    return true;
                }
                return false;
            }),
        enemies.end()
    );

    m_enemiesAliveCount = static_cast<int>(m_enemyWorld.aliveEnemiesSnapshot().size());

    // ---- Check game over ----
    if (m_lives <= 0) {
        m_gameOver = true;
        m_statusLabel->setText(QString::fromUtf8("状态: 失败!"));
        m_waveInProgress = false;
        QMessageBox::information(this, QString::fromUtf8("游戏结束"),
                                 QString::fromUtf8("你的生命值归零了!\n坚持到第 %1 关第 %2 波")
                                     .arg(m_currentLevelIndex + 1).arg(m_currentWave));
        return;
    }

    // ---- Check wave complete ----
    checkWaveComplete();

    } // end if (!m_paused)

    // ---- Update HUD and draw (always, even when paused for UI responsiveness) ----
    updateHUD();
    drawGameObjects();
}

void MainWindow::updateBullets(float dt) {
    for (auto& bullet : m_bullets) {
        if (!bullet->isExpired()) {
            bullet->update(dt, m_enemyWorld, m_enemyWorld);
        }
    }
    // Remove expired bullets
    m_bullets.erase(
        std::remove_if(m_bullets.begin(), m_bullets.end(),
                       [](const std::unique_ptr<Bullet>& b) { return b->isExpired(); }),
        m_bullets.end()
    );
}

void MainWindow::drawGameObjects() {
    m_scene->clear();

    // 1. Draw ground
    m_scene->addRect(0, 0, 700, 600, QPen(Qt::NoPen), QBrush(QColor(50, 120, 50)));

    // 2. Draw faint grid lines UNDER everything (no cell fills)
    drawGrid();

    // 3. Draw smooth path ON TOP of grid
    drawPath();

    // 4. Draw spawn/end markers
    LevelData lv = currentLevelData();
    if (!lv.waypoints.empty()) {
        Vec2 start = lv.waypoints.front();
        Vec2 end = lv.waypoints.back();
        QPointF sp = worldToScene(start);
        QPointF ep = worldToScene(end);

        m_scene->addEllipse(sp.x() - 15, sp.y() - 15, 30, 30,
                            QPen(Qt::white, 2), QBrush(QColor(50, 50, 200)));
        auto* st = m_scene->addText(QString::fromUtf8("起点"));
        st->setPos(sp.x() + 18, sp.y() - 8);
        st->setDefaultTextColor(Qt::white);

        m_scene->addEllipse(ep.x() - 15, ep.y() - 15, 30, 30,
                            QPen(Qt::white, 2), QBrush(QColor(200, 50, 50)));
        auto* et = m_scene->addText(QString::fromUtf8("终点"));
        et->setPos(ep.x() - 35, ep.y() - 8);
        et->setDefaultTextColor(Qt::white);
    }

    // Draw towers
    for (size_t i = 0; i < m_combat.towers().size(); ++i) {
        const auto& tower = m_combat.towers()[i];
        QColor color;
        switch (tower->towerType()) {
        case TowerType::Arrow: color = QColor(100, 200, 100); break;
        case TowerType::Cannon: color = QColor(200, 100, 100); break;
        case TowerType::Slow:   color = QColor(100, 100, 200); break;
        }
        float r = 20.0f;
        QPointF center = worldToScene(tower->pos());
        m_scene->addRect(center.x() - r, center.y() - r, r * 2, r * 2,
                         QPen(Qt::black, 2), QBrush(color));

        // Draw range circle for selected tower
        if (static_cast<int>(i) == m_selectedTowerIndex) {
            float range = tower->range();
            m_scene->addEllipse(center.x() - range, center.y() - range, range * 2, range * 2,
                                QPen(QColor(255, 255, 0, 100), 1), QBrush(Qt::NoBrush));
        }

        // Level text
        auto* levelText = m_scene->addText(QString::number(tower->level()));
        levelText->setPos(center.x() - 5, center.y() - 25);
        levelText->setDefaultTextColor(Qt::white);
    }

    // Draw placement preview
    drawPlacementPreview();

    // Draw enemies
    for (const auto& enemy : m_enemyWorld.enemies()) {
        if (!enemy->isAlive()) continue;
        QColor color;
        switch (enemy->enemyType()) {
        case EnemyType::Fast:  color = QColor(255, 200, 50); break;
        case EnemyType::Normal: color = QColor(200, 200, 200); break;
        case EnemyType::Tank:  color = QColor(200, 100, 50); break;
        case EnemyType::Elite: color = QColor(180, 60, 220); break;
        }
        float r = enemy->getCollisionRadius();
        QPointF center = worldToScene(enemy->getPosition());
        m_scene->addEllipse(center.x() - r, center.y() - r, r * 2, r * 2,
                            QPen(Qt::black, 1), QBrush(color));

        // HP bar
        float maxHp = enemy->getMaxHP();
        float hpRatio = (maxHp > 0.0f) ? enemy->getHP() / maxHp : 0.0f;
        float barW = r * 2;
        if (hpRatio > 0.0f) {
            // Background
            m_scene->addRect(center.x() - r, center.y() - r - 8, barW, 4,
                             QPen(Qt::NoPen), QBrush(QColor(60, 60, 60)));
            // HP
            m_scene->addRect(center.x() - r, center.y() - r - 8, barW * hpRatio, 4,
                             QPen(Qt::NoPen), QBrush(Qt::red));
        }
    }

    // Draw bullets — distinct visuals per damage type
    for (const auto& bullet : m_bullets) {
        if (bullet->isExpired()) continue;
        QPointF pt = worldToScene(bullet->getPosition());
        // Safety: skip bullets outside the visible area
        if (pt.x() < -50 || pt.x() > 750 || pt.y() < -50 || pt.y() > 650) continue;
        DamageType dmgType = bullet->getDamageType();

        switch (dmgType) {
        case DamageType::Physical: {
            // Arrow tower: small sharp dart → bright cyan pointed shape
            QPolygonF arrow;
            arrow << QPointF(pt.x(), pt.y() - 5)
                  << QPointF(pt.x() + 6, pt.y())
                  << QPointF(pt.x(), pt.y() + 5);
            m_scene->addPolygon(arrow, QPen(Qt::NoPen), QBrush(QColor(0, 220, 255)));
            break;
        }
        case DamageType::Explosive: {
            // Cannon tower: large fiery ball → orange-red with glow
            m_scene->addEllipse(pt.x() - 6, pt.y() - 6, 12, 12,
                                QPen(Qt::NoPen), QBrush(QColor(255, 80, 20, 200)));
            m_scene->addEllipse(pt.x() - 3, pt.y() - 3, 6, 6,
                                QPen(Qt::NoPen), QBrush(QColor(255, 200, 50)));
            break;
        }
        case DamageType::Magic: {
            // Slow tower: freezing bolt → blue-white with cross shape
            m_scene->addEllipse(pt.x() - 4, pt.y() - 4, 8, 8,
                                QPen(Qt::NoPen), QBrush(QColor(100, 160, 255, 200)));
            m_scene->addEllipse(pt.x() - 2, pt.y() - 2, 4, 4,
                                QPen(Qt::NoPen), QBrush(QColor(220, 240, 255)));
            break;
        }
        }
    }
}

void MainWindow::updateHUD() {
    LevelData lv = currentLevelData();
    m_levelLabel->setText(QString::fromUtf8("第 %1 关: %2").arg(lv.levelNumber).arg(lv.name));
    m_goldLabel->setText(QString::fromUtf8("金币: %1").arg(m_combat.gold()));
    m_livesLabel->setText(QString::fromUtf8("生命: %1").arg(m_lives));
    m_waveLabel->setText(QString::fromUtf8("波次: %1/%2  剩余: %3")
                             .arg(m_currentWave).arg(m_totalWaves)
                             .arg(std::max(0, (m_enemiesToSpawnInWave - m_enemiesSpawnedInWave) + m_enemiesAliveCount)));
    m_shop->setGold(m_combat.gold());

    if (m_selectedTowerIndex >= 0 &&
        m_selectedTowerIndex < static_cast<int>(m_combat.towers().size())) {
        m_infoPanel->showTowerInfo(m_combat.towers()[m_selectedTowerIndex].get(), m_combat.gold());
    }
}

void MainWindow::onTowerSelected(TowerType type) {
    m_placingTower = true;
    m_selectedTowerType = type;
    m_selectedTowerIndex = -1;
    m_infoPanel->clearInfo();
}

void MainWindow::onTowerDeselected() {
    m_placingTower = false;
}

void MainWindow::onSceneClicked(const QPointF& scenePos) {
    Vec2 worldPos = sceneToWorld(scenePos);

    // Check if clicking on an existing tower
    for (size_t i = 0; i < m_combat.towers().size(); ++i) {
        const auto& tower = m_combat.towers()[i];
        Vec2 d = worldPos - tower->pos();
        if (lengthSq(d) <= 22.0f * 22.0f) {
            m_selectedTowerIndex = static_cast<int>(i);
            m_placingTower = false;
            m_shop->clearSelection();
            m_infoPanel->showTowerInfo(tower.get(), m_combat.gold());
            return;
        }
    }

    // If placing a tower - snap to grid
    if (m_placingTower) {
        Vec2 snapped = snapToGrid(worldPos);
        if (!isValidPlacement(snapped)) return;

        int col = cellCol(snapped.x);
        int row = cellRow(snapped.y);

        bool ok = m_combat.placeTower(snapped, m_selectedTowerType, &m_spatialIndex);
        if (ok) {
            m_gridOccupied[col][row] = true;
            m_placingTower = false;
            m_shop->clearSelection();
        }
    } else {
        m_selectedTowerIndex = -1;
        m_infoPanel->clearInfo();
    }
}

void MainWindow::onUpgradeRequested() {
    if (m_selectedTowerIndex < 0) return;
    bool ok = m_combat.upgradeTower(m_selectedTowerIndex);
    if (ok) {
        m_infoPanel->showTowerInfo(m_combat.towers()[m_selectedTowerIndex].get(), m_combat.gold());
    }
}

void MainWindow::onSellRequested() {
    if (m_selectedTowerIndex < 0) return;
    // Clear grid occupancy
    const auto& tower = m_combat.towers()[m_selectedTowerIndex];
    int col = cellCol(tower->pos().x);
    int row = cellRow(tower->pos().y);
    m_gridOccupied[col][row] = false;

    m_combat.sellTower(m_selectedTowerIndex);
    m_selectedTowerIndex = -1;
    m_infoPanel->clearInfo();
}

void MainWindow::onPauseToggled() {
    m_paused = !m_paused;
    if (m_paused) {
        m_pauseBtn->setText(QString::fromUtf8("继续"));
        m_statusLabel->setText(QString::fromUtf8("状态: 已暂停"));
    } else {
        m_pauseBtn->setText(QString::fromUtf8("暂停"));
        m_statusLabel->setText(QString::fromUtf8("状态: 运行中"));
    }
}

void MainWindow::onSpeedToggled() {
    if (m_gameSpeed >= 2.0f) {
        m_gameSpeed = 1.0f;
        m_speedBtn->setText(QString::fromUtf8("加速"));
    } else {
        m_gameSpeed = 2.0f;
        m_speedBtn->setText(QString::fromUtf8("1x"));
    }
}

void MainWindow::startNextWave() {
    if (m_gameOver || m_levelComplete) return;

    m_currentWave++;
    m_enemiesSpawnedInWave = 0;
    // Gentle start: wave 1=3, wave 2=4, wave 3=5, then grows
    if (m_currentWave <= 2)
        m_enemiesToSpawnInWave = 2 + m_currentWave;       // 3, 4
    else if (m_currentWave <= 4)
        m_enemiesToSpawnInWave = 3 + m_currentWave;       // 6, 7
    else
        m_enemiesToSpawnInWave = 5 + m_currentWave * 2;   // wave5=15, etc.
    m_enemiesAliveCount = 0;
    m_waveSpawnTimer = 0.0f;
    m_waveInProgress = true;
    m_betweenWaves = false;

    // Wave 1 of each level: give extra preparation time
    if (m_currentWave == 1) {
        m_prepTimer = m_prepDuration;
        m_statusLabel->setText(QString::fromUtf8("状态: 准备迎战... %1秒后敌人抵达").arg(static_cast<int>(m_prepDuration)));
    } else {
        m_prepTimer = 0.0f;
        m_statusLabel->setText(QString::fromUtf8("状态: 第 %1 波来袭!").arg(m_currentWave));
    }
}

void MainWindow::checkWaveComplete() {
    if (!m_waveInProgress) return;

    if (m_enemiesSpawnedInWave >= m_enemiesToSpawnInWave && m_enemiesAliveCount <= 0) {
        m_waveInProgress = false;

        int bonus = 20 + m_currentWave * 5;
        m_combat.addGold(bonus);

        if (m_currentWave >= m_totalWaves) {
            // Level complete!
            checkLevelComplete();
            return;
        }

        m_betweenWaves = true;
        m_waveDelayTimer = 0.0f;
        m_statusLabel->setText(QString::fromUtf8("状态: 准备下一波... (第 %1 波完成)").arg(m_currentWave));
    }
}

void MainWindow::checkLevelComplete() {
    m_waveInProgress = false;
    m_betweenWaves = false;

    if (m_currentLevelIndex + 1 >= static_cast<int>(m_levels.size())) {
        // Game won!
        m_gameOver = true;
        m_statusLabel->setText(QString::fromUtf8("状态: 全部通关!"));
        QMessageBox::information(this, QString::fromUtf8("恭喜通关!"),
                                 QString::fromUtf8("你成功通过了全部 %1 关!\n最终金币: %2")
                                     .arg(m_levels.size()).arg(m_combat.gold()));
        return;
    }

    // Advance to next level
    m_levelComplete = true;
    m_statusLabel->setText(QString::fromUtf8("状态: 关卡完成!"));
    QMessageBox::information(this, QString::fromUtf8("关卡通过!"),
                             QString::fromUtf8("第 %1 关完成!\n准备进入第 %2 关...")
                                 .arg(m_currentLevelIndex + 1).arg(m_currentLevelIndex + 2));

    loadLevel(m_currentLevelIndex + 1);
    m_levelComplete = false;
    QTimer::singleShot(500, this, &MainWindow::startNextWave);
}

// ===== Level system =====

void MainWindow::initLevels() {
    // Level 1: Straight line - easy (aligned to grid row 6 center = 325)
    {
        LevelData lv;
        lv.levelNumber = 1;
        lv.name = QString::fromUtf8("直线小道");
        lv.waypoints = { {0, 325}, {700, 325} };
        lv.pathWidth = 50.0f;  // exactly 1 cell wide
        lv.totalWaves = 5;
        lv.startGold = 300;
        lv.startLives = 20;
        lv.enemyHpMult = 0.7f;
        lv.enemySpeedMult = 0.8f;
        lv.spawnInterval = 1.2f;
        m_levels.push_back(lv);
    }

    // Level 2: L-shaped - medium (aligned to grid)
    {
        LevelData lv;
        lv.levelNumber = 2;
        lv.name = QString::fromUtf8("曲折走廊");
        lv.waypoints = {
            {0, 125},     // row 2 center
            {275, 125},   // col 5 center
            {275, 475},   // row 9 center
            {700, 475}
        };
        lv.pathWidth = 50.0f;
        lv.totalWaves = 7;
        lv.startGold = 400;
        lv.startLives = 20;
        lv.enemyHpMult = 1.0f;
        lv.enemySpeedMult = 1.0f;
        lv.spawnInterval = 1.0f;
        m_levels.push_back(lv);
    }

    // Level 3: S-curve - hard (aligned to grid)
    {
        LevelData lv;
        lv.levelNumber = 3;
        lv.name = QString::fromUtf8("蛇形险路");
        lv.waypoints = {
            {0, 275},     // row 5 center
            {125, 275},   // col 2 center
            {125, 75},    // row 1 center
            {275, 75},    // col 5 center
            {275, 525},   // row 10 center
            {525, 525},   // col 10 center
            {525, 175},   // row 3 center
            {700, 175}
        };
        lv.pathWidth = 50.0f;
        lv.totalWaves = 10;
        lv.startGold = 500;
        lv.startLives = 20;
        lv.enemyHpMult = 1.4f;
        lv.enemySpeedMult = 1.2f;
        lv.spawnInterval = 0.85f;
        m_levels.push_back(lv);
    }
}

void MainWindow::loadLevel(int levelIndex) {
    if (levelIndex < 0 || levelIndex >= static_cast<int>(m_levels.size())) return;

    m_currentLevelIndex = levelIndex;
    LevelData lv = m_levels[levelIndex];

    // Reset game state
    m_currentWave = 0;
    m_totalWaves = lv.totalWaves;
    m_lives = lv.startLives;
    m_combat.setGold(lv.startGold);
    m_spawnInterval = lv.spawnInterval;
    m_waveInProgress = false;
    m_betweenWaves = false;
    m_waveDelayTimer = 0.0f;
    m_waveSpawnTimer = 0.0f;
    m_prepTimer = 0.0f;
    m_gameOver = false;
    m_levelComplete = false;
    m_placingTower = false;
    m_selectedTowerIndex = -1;
    m_goldTimer = 0.0f;
    m_enemiesAliveCount = 0;

    // Clear towers
    while (!m_combat.towers().empty()) {
        m_combat.sellTower(0);
    }
    // Clear grid occupancy
    for (int c = 0; c < kGridCols; ++c)
        for (int r = 0; r < kGridRows; ++r)
            m_gridOccupied[c][r] = false;

    // Clear bullets
    m_bullets.clear();

    // Clear enemies
    m_enemyWorld.enemiesMutable().clear();

    m_shop->clearSelection();
    m_infoPanel->clearInfo();

    m_statusLabel->setText(QString::fromUtf8("状态: 第 %1 关 - %2").arg(lv.levelNumber).arg(lv.name));
}

LevelData MainWindow::currentLevelData() const {
    if (m_currentLevelIndex >= 0 && m_currentLevelIndex < static_cast<int>(m_levels.size()))
        return m_levels[m_currentLevelIndex];
    return {};
}

// ===== Grid helpers =====

Vec2 MainWindow::snapToGrid(const Vec2& worldPos) const {
    int col = cellCol(worldPos.x);
    int row = cellRow(worldPos.y);
    return cellCenter(col, row);
}

int MainWindow::cellCol(float x) const {
    return std::clamp(static_cast<int>(std::floor(x / kCellSize)), 0, kGridCols - 1);
}

int MainWindow::cellRow(float y) const {
    return std::clamp(static_cast<int>(std::floor(y / kCellSize)), 0, kGridRows - 1);
}

Vec2 MainWindow::cellCenter(int col, int row) const {
    return Vec2{(col + 0.5f) * kCellSize, (row + 0.5f) * kCellSize};
}

bool MainWindow::isCellOnPath(int col, int row) const {
    Vec2 center = cellCenter(col, row);
    LevelData lv = currentLevelData();
    if (lv.waypoints.size() < 2) return false;

    // Only the path's own half-width — no extra margin
    float halfPath = lv.pathWidth / 2.0f;
    float halfPathSq = halfPath * halfPath;

    // Check distance to each path segment
    for (size_t i = 0; i < lv.waypoints.size() - 1; ++i) {
        Vec2 a = lv.waypoints[i];
        Vec2 b = lv.waypoints[i + 1];
        Vec2 ab = b - a;
        float lenSq = lengthSq(ab);
        if (lenSq < 1e-6f) {
            if (lengthSq(center - a) <= halfPathSq) return true;
            continue;
        }
        float t = dot(center - a, ab) / lenSq;
        t = std::clamp(t, 0.0f, 1.0f);
        Vec2 closest = a + ab * t;
        if (lengthSq(center - closest) <= halfPathSq) return true;
    }
    return false;
}

bool MainWindow::isOccupied(int col, int row) const {
    if (col < 0 || col >= kGridCols || row < 0 || row >= kGridRows) return true;
    return m_gridOccupied[col][row];
}

bool MainWindow::isValidPlacement(const Vec2& worldPos) const {
    int col = cellCol(worldPos.x);
    int row = cellRow(worldPos.y);
    if (col < 0 || col >= kGridCols || row < 0 || row >= kGridRows) return false;
    if (isCellOnPath(col, row)) return false;
    if (isOccupied(col, row)) return false;
    return true;
}

// ===== Drawing helpers =====

void MainWindow::drawGrid() {
    // Only draw faint grid lines — the path renders on top and stays smooth
    QPen gridPen(QColor(255, 255, 255, 18), 0.5);
    for (int c = 0; c <= kGridCols; ++c) {
        float x = c * kCellSize;
        m_scene->addLine(x, 0, x, 600, gridPen);
    }
    for (int r = 0; r <= kGridRows; ++r) {
        float y = r * kCellSize;
        m_scene->addLine(0, y, 700, y, gridPen);
    }
}

void MainWindow::drawPath() {
    LevelData lv = currentLevelData();
    if (lv.waypoints.size() < 2) return;

    float hw = lv.pathWidth / 2.0f;
    QColor pathFill(160, 140, 100);       // warm road color
    QColor pathBorder(80, 60, 30);        // dark brown edge
    QColor pathCenterLine(200, 180, 140); // lighter center dash

    for (size_t i = 0; i < lv.waypoints.size() - 1; ++i) {
        Vec2 a = lv.waypoints[i];
        Vec2 b = lv.waypoints[i + 1];
        Vec2 dir = b - a;
        float len = length(dir);
        if (len < 1e-6f) continue;
        Vec2 nd = normalize(dir);
        Vec2 perp{-nd.y, nd.x};

        // Road segment polygon
        QPointF p1 = worldToScene(a + perp * (-hw));
        QPointF p2 = worldToScene(b + perp * (-hw));
        QPointF p3 = worldToScene(b + perp * hw);
        QPointF p4 = worldToScene(a + perp * hw);

        // Fill + border
        QPolygonF poly;
        poly << p1 << p2 << p3 << p4;
        m_scene->addPolygon(poly, QPen(pathBorder, 2.5), QBrush(pathFill));

        // Dashed center line
        float dashLen = 16.0f;
        float gapLen = 12.0f;
        float pos = 0.0f;
        QPen dashPen(pathCenterLine, 1.5, Qt::DashLine);
        while (pos < len) {
            float end = std::min(pos + dashLen, len);
            Vec2 s = a + nd * pos;
            Vec2 e = a + nd * end;
            QPointF sp = worldToScene(s);
            QPointF ep = worldToScene(e);
            m_scene->addLine(sp.x(), sp.y(), ep.x(), ep.y(), dashPen);
            pos += dashLen + gapLen;
        }
    }

    // Waypoint joint circles (smooth corners)
    for (const auto& wp : lv.waypoints) {
        QPointF pt = worldToScene(wp);
        m_scene->addEllipse(pt.x() - hw, pt.y() - hw, hw * 2, hw * 2,
                            QPen(pathBorder, 2.5), QBrush(pathFill));
    }

    // Waypoint dots
    for (const auto& wp : lv.waypoints) {
        QPointF pt = worldToScene(wp);
        m_scene->addEllipse(pt.x() - 4, pt.y() - 4, 8, 8,
                            QPen(Qt::NoPen), QBrush(QColor(220, 200, 120)));
    }
}

void MainWindow::drawPlacementPreview() {
    if (!m_placingTower || !m_mouseOnScene) return;

    Vec2 worldPos = sceneToWorld(m_mouseScenePos);
    Vec2 snapped = snapToGrid(worldPos);
    bool valid = isValidPlacement(snapped);
    QPointF pt = worldToScene(snapped);
    float hs = kCellSize / 2.0f;

    QColor fill = valid ? QColor(0, 255, 0, 80) : QColor(255, 0, 0, 80);
    QColor border = valid ? QColor(0, 200, 0, 160) : QColor(200, 0, 0, 160);

    m_scene->addRect(pt.x() - hs, pt.y() - hs, kCellSize, kCellSize,
                     QPen(border, 2), QBrush(fill));

    // Show range preview
    TowerModel model = makeTowerModel(m_selectedTowerType, 1);
    float range = model.stats().range;
    m_scene->addEllipse(pt.x() - range, pt.y() - range, range * 2, range * 2,
                        QPen(QColor(255, 255, 255, 80), 1, Qt::DashLine), QBrush(Qt::NoBrush));
}

// ============ 新增三个设置窗口信号槽实现 ============
void MainWindow::onVolumeChanged(float musicVol, float sfxVol)
{
    m_audioMgr->setBGMVolume(musicVol);
    m_audioMgr->setSoundVolume(sfxVol);
}

void MainWindow::onLevelSwitch(int newLevel)
{
    loadLevel(newLevel - 1);
}

void MainWindow::onGameRestart()
{
    loadLevel(m_currentLevelIndex);
    QTimer::singleShot(500, this, &MainWindow::startNextWave);
}

} // namespace td
