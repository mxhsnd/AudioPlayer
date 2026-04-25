#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QObject>
#include <QList>
#include "sound.h"

// Forward declaration
class SoundButton;

class AudioManager : public QObject
{
    Q_OBJECT
public:
    explicit AudioManager(QObject *parent = nullptr);
    ~AudioManager();

    // Data Management
    void addSound(Sound *sound);
    void removeSound(Sound *sound);
    void clearAll();
    
    // Accessors
    QList<Sound*> getAllSounds() const;
    Sound* getSoundByName(const QString &name) const;

    // Bulk Control
    void stopAll();
    void setGlobalVolume(float volume); // 0.0 to 1.0
    
    // Future expansion: Concurrent/Solo logic can move here

signals:
    void soundAdded(Sound *sound);
    void soundRemoved(Sound *sound);

private:
    QList<Sound*> m_sounds;
};

#endif // AUDIOMANAGER_H
