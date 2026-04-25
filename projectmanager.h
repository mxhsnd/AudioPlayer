#ifndef PROJECTMANAGER_H
#define PROJECTMANAGER_H

#include <QObject>
#include <QJsonObject>
#include <QTimer>

class ProjectManager : public QObject
{
    Q_OBJECT
public:
    explicit ProjectManager(QObject *parent = nullptr);

    // I/O Operations
    bool saveProjectToFile(const QString &filePath, const QJsonObject &data);
    QJsonObject loadProjectFromFile(const QString &filePath);

    // Auto-Save Management
    void setAutoSaveInterval(int msec);
    void startAutoSave();
    void stopAutoSave();

signals:
    void autoSaveRequested();

private slots:
    void onAutoSaveTimeout();

private:
    QTimer *m_autoSaveTimer;
};

#endif // PROJECTMANAGER_H
