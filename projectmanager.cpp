#include "projectmanager.h"
#include <QFile>
#include <QJsonDocument>
#include <QDebug>
#include <QCoreApplication>
#include <QDir>

ProjectManager::ProjectManager(QObject *parent)
    : QObject(parent)
    , m_autoSaveTimer(new QTimer(this))
{
    connect(m_autoSaveTimer, &QTimer::timeout, this, &ProjectManager::onAutoSaveTimeout);
}

void ProjectManager::setAutoSaveInterval(int msec)
{
    m_autoSaveTimer->setInterval(msec);
}

void ProjectManager::startAutoSave()
{
    if (!m_autoSaveTimer->isActive()) {
        m_autoSaveTimer->start();
    }
}

void ProjectManager::stopAutoSave()
{
    m_autoSaveTimer->stop();
}

void ProjectManager::onAutoSaveTimeout()
{
    emit autoSaveRequested();
}

bool ProjectManager::saveProjectToFile(const QString &filePath, const QJsonObject &data)
{
    // Atomic save strategy: Write to temp -> Rename
    QString tempPath = filePath + ".tmp";
    
    QFile file(tempPath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "ProjectManager: Could not open temp file for writing:" << tempPath;
        return false;
    }
    
    file.write(QJsonDocument(data).toJson());
    file.close();
    
    if (QFile::exists(filePath)) {
        if (!QFile::remove(filePath)) {
             qWarning() << "ProjectManager: Could not remove old file:" << filePath;
             // Try to proceed anyway? Or fail? 
             // Windows might lock file. 
             return false;
        }
    }
    
    if (!QFile::rename(tempPath, filePath)) {
        qWarning() << "ProjectManager: Could not rename temp file to target:" << filePath;
        return false;
    }
    
    return true;
}

QJsonObject ProjectManager::loadProjectFromFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QJsonObject(); // Return empty object on null
    }
    
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();
    
    if (doc.isNull() || !doc.isObject()) {
        return QJsonObject();
    }
    
    return doc.object();
}
