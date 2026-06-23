#include "SettingsDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>

namespace td {

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("游戏设置");
    setFixedSize(320, 260);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);

    // 关卡选择行
    QHBoxLayout* levelLayout = new QHBoxLayout();
    mainLayout->addLayout(levelLayout);
    levelLayout->addWidget(new QLabel("选择关卡："));
    m_levelCombo = new QComboBox();
    m_levelCombo->addItems({"关卡1", "关卡2", "关卡3"});
    levelLayout->addWidget(m_levelCombo);

    // 音乐音量行
    QHBoxLayout* musicLayout = new QHBoxLayout();
    mainLayout->addLayout(musicLayout);
    musicLayout->addWidget(new QLabel("音乐音量："));
    m_musicSlider = new QSlider(Qt::Horizontal);
    m_musicSlider->setRange(0, 100);
    m_musicSlider->setValue(80);
    musicLayout->addWidget(m_musicSlider);

    // 音效音量行
    QHBoxLayout* sfxLayout = new QHBoxLayout();
    mainLayout->addLayout(sfxLayout);
    sfxLayout->addWidget(new QLabel("音效音量："));
    m_sfxSlider = new QSlider(Qt::Horizontal);
    m_sfxSlider->setRange(0, 100);
    m_sfxSlider->setValue(80);
    sfxLayout->addWidget(m_sfxSlider);

    // 按钮行
    QHBoxLayout* btnLayout = new QHBoxLayout();
    mainLayout->addLayout(btnLayout);
    m_restartBtn = new QPushButton("重新开始");
    m_closeBtn = new QPushButton("关闭");
    btnLayout->addWidget(m_restartBtn);
    btnLayout->addWidget(m_closeBtn);

    // ========== 信号槽绑定（全部修复无报错）==========
    // 关卡切换
    connect(m_levelCombo, &QComboBox::currentIndexChanged, this, [this](int idx){
        emit levelSelected(idx + 1);
    });

    // 音量同步更新（修复lambda缺少int参数）
    auto updateVol = [this](int val){
        float m = static_cast<float>(m_musicSlider->value()) / 100.0f;
        float s = static_cast<float>(m_sfxSlider->value()) / 100.0f;
        emit volumeChanged(m, s);
    };
    connect(m_musicSlider, &QSlider::valueChanged, this, updateVol);
    connect(m_sfxSlider, &QSlider::valueChanged, this, updateVol);

    // 重启按钮
    connect(m_restartBtn, &QPushButton::clicked, this, [this](){
        m_needRestart = true;
        emit restartGame();
        close();
    });

    // 关闭按钮
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::close);
}

int SettingsDialog::selectedLevel() const
{
    return m_levelCombo->currentIndex() + 1;
}

float SettingsDialog::musicVolume() const
{
    return static_cast<float>(m_musicSlider->value()) / 100.0f;
}

float SettingsDialog::sfxVolume() const
{
    return static_cast<float>(m_sfxSlider->value()) / 100.0f;
}

bool SettingsDialog::restartRequested() const
{
    return m_needRestart;
}

} // namespace td
