#pragma once
#include <QDialog>
#include <QComboBox>
#include <QSlider>
#include <QPushButton>
#include <QLabel>

namespace td {

class SettingsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget* parent = nullptr);

    int selectedLevel() const;
    float musicVolume() const;
    float sfxVolume() const;
    bool restartRequested() const;

signals:
    void levelSelected(int level);
    void restartGame();
    void volumeChanged(float music, float sfx);

private:
    QComboBox* m_levelCombo;
    QSlider* m_musicSlider;
    QSlider* m_sfxSlider;
    QPushButton* m_restartBtn;
    QPushButton* m_closeBtn;
    bool m_needRestart = false;
};

} // namespace td
