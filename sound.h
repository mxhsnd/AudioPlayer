#ifndef SOUND_H
#define SOUND_H

#include <QObject>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QUrl>
#include <QFileInfo>
#include <QMediaDevices>
#include <QAudioDevice>

class Sound : public QObject
{
    Q_OBJECT
public:
    explicit Sound(const QString &filePath, QObject *parent = nullptr);
    ~Sound();

    void play();
    void pause();
    void stop();
    void setVolume(float volume); // 0.0 to 1.0
    void setPosition(qint64 position);
    qint64 duration() const;
    qint64 position() const;
    
    bool isPlaying() const;
    float getVolume() const;
    QString getName() const;
    QString getFilePath() const;
    bool isValid() const { return !m_filePath.isEmpty(); } // Simple check
    
    void updateAudioDevice(); // Update to current default device

signals:
    void positionChanged(qint64 position);
    void durationChanged(qint64 duration);
    void playbackStateChanged(QMediaPlayer::PlaybackState newState);
    void errorOccurred(const QString &errorString);

private slots:
    void onMediaStatusChanged(QMediaPlayer::MediaStatus status);
    void onPlayerPositionChanged(qint64 position);

private:
    QString m_filePath;
    QString m_name;
    QMediaPlayer *m_player;
    QAudioOutput *m_audioOutput;
    qint64 m_restoredPosition = -1; // For deferred initialization
};

#endif // SOUND_H
