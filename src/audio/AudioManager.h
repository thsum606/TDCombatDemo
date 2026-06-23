#pragma once
#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QString>

namespace td {

class AudioManager : public QObject
{
    Q_OBJECT
public:
    static AudioManager& instance();

    void playBGM(const QString& filePath);
    void stopBGM();
    void setBGMVolume(float vol);

    void playSFX(const QString& filePath);
    void setSFXVolume(float vol);
    void setSoundVolume(float vol) { setSFXVolume(vol); }

private slots:
    void onBGMStateChanged(QMediaPlayer::PlaybackState state);

private:
    explicit AudioManager(QObject* parent = nullptr);

    QMediaPlayer* m_bgmPlayer;
    QAudioOutput* m_bgmAudioOut;
    QString m_currentBGMFile;
    float m_musicVol = 0.8f;

    QMediaPlayer* m_sfxPlayer;
    QAudioOutput* m_sfxAudioOut;
    float m_sfxVol = 0.8f;
};

}
