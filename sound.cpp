#include "sound.h"

Sound::Sound(const QString &filePath, QObject *parent)
    : QObject(parent)
    , m_filePath(filePath)
    , m_player(new QMediaPlayer(this))
    , m_audioOutput(new QAudioOutput(this))
{
    m_name = QFileInfo(filePath).fileName();
    
    m_player->setAudioOutput(m_audioOutput);
    m_player->setSource(QUrl::fromLocalFile(filePath));
    
    // Default full volume
    m_audioOutput->setVolume(1.0);

    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, &Sound::onMediaStatusChanged);
    connect(m_player, &QMediaPlayer::playbackStateChanged, this, &Sound::playbackStateChanged);
    connect(m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &errorString){
        emit errorOccurred(errorString);
    });
    

    
    // Forward signals
    connect(m_player, &QMediaPlayer::positionChanged, this, &Sound::onPlayerPositionChanged);
    connect(m_player, &QMediaPlayer::durationChanged, this, &Sound::durationChanged);
    
    // Monitor audio device changes (Qt 6 uses static signals via QMediaDevices object)
    QMediaDevices *mediaDevices = new QMediaDevices(this);
    connect(mediaDevices, &QMediaDevices::audioOutputsChanged, this, &Sound::updateAudioDevice);
}

Sound::~Sound()
{
}

void Sound::play()
{
    if (m_player->playbackState() == QMediaPlayer::PausedState) {
        m_player->play();
    } else if (m_player->playbackState() == QMediaPlayer::StoppedState) {
        m_player->play();
    }
}

void Sound::pause()
{
    if (m_player->playbackState() == QMediaPlayer::PlayingState) {
        m_player->pause();
    }
}

void Sound::stop()
{
    m_player->stop();
}

void Sound::setVolume(float volume)
{
    m_audioOutput->setVolume(volume);
}

void Sound::setPosition(qint64 position)
{
    m_restoredPosition = position; // Always enforce optimistic UI
    if (m_player->mediaStatus() != QMediaPlayer::NoMedia && m_player->mediaStatus() != QMediaPlayer::LoadingMedia) {
        m_player->setPosition(position);
    }
}

qint64 Sound::duration() const
{
    return m_player->duration();
}

qint64 Sound::position() const
{
    if (m_restoredPosition >= 0) return m_restoredPosition;
    return m_player->position();
}

bool Sound::isPlaying() const
{
    return m_player->playbackState() == QMediaPlayer::PlayingState;
}

float Sound::getVolume() const
{
    return m_audioOutput->volume();
}

QString Sound::getName() const
{
    return m_name;
}

QString Sound::getFilePath() const
{
    return m_filePath;
}

void Sound::updateAudioDevice()
{
    // Get the current default audio output device
    QAudioDevice defaultDevice = QMediaDevices::defaultAudioOutput();
    
    // Only update if the device is valid and different
    if (defaultDevice.isNull()) return;
    
    // Save current volume before switching
    float currentVolume = m_audioOutput->volume();
    
    // Set the new device
    m_audioOutput->setDevice(defaultDevice);
    
    // Restore volume
    m_audioOutput->setVolume(currentVolume);
}

void Sound::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    if ((status == QMediaPlayer::LoadedMedia || status == QMediaPlayer::BufferedMedia) && m_restoredPosition >= 0) {
        m_player->setPosition(m_restoredPosition);
    }
}

void Sound::onPlayerPositionChanged(qint64 position)
{
    // Check if we are synced with restored position (Seek completed)
    if (m_restoredPosition >= 0) {
        // Tolerance: 500ms
        if (std::abs(position - m_restoredPosition) < 500) {
            m_restoredPosition = -1; // Synced, release lock
        }
        else {
             // Still lagging/old position, ignore 'position' arg and emit restored one
        }
    }
    emit positionChanged(this->position());
}
