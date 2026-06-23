#include "AudioManager.h"
#include <QDir>
#include <QCoreApplication>
#include <algorithm>

namespace td {

AudioManager& AudioManager::instance()
{
    // 去掉nullptr，静态对象无参构造
    static AudioManager ins;
    return ins;
}

AudioManager::AudioManager(QObject* parent)
    : QObject(parent)
{
    // ========== BGM 循环播放器 ==========
    m_bgmPlayer = new QMediaPlayer(this);
    m_bgmAudioOut = new QAudioOutput(this);
    m_bgmPlayer->setAudioOutput(m_bgmAudioOut);
    m_bgmAudioOut->setVolume(qreal(m_musicVol));

    // Qt 6.10 循环：播放结束后重新播放
    connect(m_bgmPlayer, &QMediaPlayer::playbackStateChanged,
            this, &AudioManager::onBGMStateChanged);

    // ========== 音效播放器（单次播放） ==========
    m_sfxPlayer = new QMediaPlayer(this);
    m_sfxAudioOut = new QAudioOutput(this);
    m_sfxPlayer->setAudioOutput(m_sfxAudioOut);
    m_sfxAudioOut->setVolume(qreal(m_sfxVol));
}

void AudioManager::playBGM(const QString& file)
{
    QString path = QCoreApplication::applicationDirPath() + "/../src/audio/" + file;
    m_currentBGMFile = path;
    m_bgmPlayer->setSource(QUrl::fromLocalFile(path));
    m_bgmPlayer->play();
}

void AudioManager::stopBGM()
{
    m_bgmPlayer->stop();
}

void AudioManager::onBGMStateChanged(QMediaPlayer::PlaybackState state)
{
    if (state == QMediaPlayer::StoppedState && !m_currentBGMFile.isEmpty()) {
        // 循环播放
        m_bgmPlayer->setSource(QUrl::fromLocalFile(m_currentBGMFile));
        m_bgmPlayer->play();
    }
}

void AudioManager::setBGMVolume(float vol)
{
    vol = std::clamp(vol, 0.f, 1.f);
    m_musicVol = vol;
    m_bgmAudioOut->setVolume(qreal(vol));
}

void AudioManager::playSFX(const QString& file)
{
    QString path = QCoreApplication::applicationDirPath() + "/../src/audio/" + file;
    m_sfxPlayer->setSource(QUrl::fromLocalFile(path));
    m_sfxPlayer->play();
}

void AudioManager::setSFXVolume(float vol)
{
    vol = std::clamp(vol, 0.f, 1.f);
    m_sfxVol = vol;
    m_sfxAudioOut->setVolume(qreal(vol));
}

} // namespace td
