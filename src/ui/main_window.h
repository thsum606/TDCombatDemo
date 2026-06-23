#pragma once

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QTimer>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "combat_system.h"
#include "enemy_sample.h"
#include "tower_shop.h"
#include "tower_info_panel.h"
#include <array>
#include "audio/AudioManager.h"
#include "ui/SettingsDialog.h"

namespace td {

// ---- Level definition ----
struct LevelData {
    int levelNumber;
    QString name;
    std::vector<Vec2> waypoints;   // path waypoints
    float pathWidth;               // width of the path
    int totalWaves;                // number of waves
    int startGold;
    int startLives;
    float enemyHpMult;             // enemy HP multiplier
    float enemySpeedMult;          // enemy speed multiplier
    float spawnInterval;           // time between spawns
};

// ---- Grid system ----
constexpr float kCellSize = 50.0f;
constexpr int kGridCols = 14;   // 700 / 50
constexpr int kGridRows = 12;   // 600 / 50

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private slots:
    void gameLoop();
    void onTowerSelected(TowerType type);
    void onTowerDeselected();
    void onSceneClicked(const QPointF& scenePos);
    void onUpgradeRequested();
    void onSellRequested();
    void onPauseToggled();
    void onSpeedToggled();
    void startNextWave();
    void checkWaveComplete();
    void checkLevelComplete();
    void onVolumeChanged(float musicVol, float sfxVol);
    void onLevelSwitch(int newLevel);
    void onGameRestart();

private:
    void setupUI();
    void updateHUD();
    void updateBullets(float dt);
    void drawGameObjects();
    void drawGrid();
    void drawPath();
    void drawPlacementPreview();

    // Level system
    void initLevels();
    void loadLevel(int levelIndex);
    LevelData currentLevelData() const;

    // Grid helpers
    Vec2 snapToGrid(const Vec2& worldPos) const;
    int cellCol(float x) const;
    int cellRow(float y) const;
    Vec2 cellCenter(int col, int row) const;
    bool isCellOnPath(int col, int row) const;
    bool isOccupied(int col, int row) const;
    bool isValidPlacement(const Vec2& worldPos) const;

    // Core systems
    CombatSystem m_combat;
    EnemyWorldSample m_enemyWorld;
    std::vector<std::unique_ptr<Bullet>> m_bullets;

    // Graphics
    QGraphicsScene* m_scene;
    QGraphicsView* m_view;

    // HUD
    QLabel* m_goldLabel;
    QLabel* m_livesLabel;
    QLabel* m_waveLabel;
    QLabel* m_statusLabel;
    QLabel* m_levelLabel;

    // Side panel
    TowerShop* m_shop;
    TowerInfoPanel* m_infoPanel;

    // Controls
    QPushButton* m_pauseBtn;
    QPushButton* m_speedBtn;

    // Level data
    std::vector<LevelData> m_levels;
    int m_currentLevelIndex{0};

    // Grid occupancy (col, row) -> has tower
    bool m_gridOccupied[kGridCols][kGridRows]{};

    // Mouse position for placement preview
    QPointF m_mouseScenePos;
    bool m_mouseOnScene{false};

    // Game state
    QTimer* m_timer;
    bool m_paused{false};
    float m_gameSpeed{1.0f};
    int m_lives{20};
    int m_currentWave{0};
    int m_totalWaves{10};
    int m_enemiesSpawnedInWave{0};
    int m_enemiesToSpawnInWave{0};
    int m_enemiesAliveCount{0};
    float m_waveSpawnTimer{0.0f};
    float m_spawnInterval{0.8f};
    float m_waveDelayTimer{0.0f};
    float m_waveDelayDuration{3.0f};
    bool m_waveInProgress{false};
    bool m_betweenWaves{false};
    bool m_gameOver{false};
    bool m_levelComplete{false};
    float m_prepTimer{0.0f};          // countdown before first enemy
    float m_prepDuration{5.0f};       // prep time for wave 1
    TowerType m_selectedTowerType{TowerType::Arrow};
    bool m_placingTower{false};
    int m_selectedTowerIndex{-1};
    float m_goldTimer{0.0f};

    // ========== 新增 音频与设置弹窗 ==========
    AudioManager* m_audioMgr;
    SettingsDialog* m_settingDlg;

    // Spatial index for splash bullets
    UniformGridSpatialIndex m_spatialIndex;
};

} // namespace td
