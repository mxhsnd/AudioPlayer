#include "audiomanager.h"
#include <QDebug>

AudioManager::AudioManager(QObject *parent)
    : QObject(parent)
{
}

AudioManager::~AudioManager()
{
    clearAll();
}

void AudioManager::addSound(Sound *sound)
{
    if (!sound) return;
    if (m_sounds.contains(sound)) return;

    m_sounds.append(sound);
    emit soundAdded(sound);
}

void AudioManager::removeSound(Sound *sound)
{
    if (!sound) return;
    if (m_sounds.removeOne(sound)) {
        emit soundRemoved(sound);
         // Note: We don't delete sound here yet, MainWindow manages deletion for now 
         // or we can delete if we take full ownership. 
         // For Step 1 transition, we just manage the list. Deletion happens in MainWindow logic.
    }
}

void AudioManager::clearAll()
{
    // In final refactor, this should delete sounds. 
    // Currently MainWindow destructor calls qDeleteAll(m_sounds).
    // We will assume ownership eventually.
    // For now, just clear list. logic in MainWindow destructor needs update.
    qDeleteAll(m_sounds);
    m_sounds.clear();
}

QList<Sound*> AudioManager::getAllSounds() const
{
    return m_sounds;
}

Sound* AudioManager::getSoundByName(const QString &name) const
{
    for (Sound *s : m_sounds) {
        if (s->getName() == name) return s;
    }
    return nullptr;
}

void AudioManager::stopAll()
{
    for (Sound *sound : m_sounds) {
        sound->stop();
    }
}

void AudioManager::setGlobalVolume(float volume)
{
    for (Sound *sound : m_sounds) {
        sound->setVolume(volume);
    }
}
