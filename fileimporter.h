#ifndef FILEIMPORTER_H
#define FILEIMPORTER_H

#include <QObject>
#include <QList>
#include <QUrl>
#include <QStringList>
#include <QFutureWatcher>

class FileImporter : public QObject
{
    Q_OBJECT
public:
    explicit FileImporter(QObject *parent = nullptr);

    // Main entry: Import from URLs (Drag & Drop)
    void importFiles(const QList<QUrl> &urls);
    
    // Optional: Direct file list
    void importLocalFiles(const QStringList &paths);

    void cancel();

signals:
    void importStarted();
    void filesReady(const QStringList &files);
    void importFinished(); // Emitted when all done or cancelled

private slots:
    void onValidationFinished();

private:
    QFutureWatcher<QStringList> *m_watcher;
};

#endif // FILEIMPORTER_H
