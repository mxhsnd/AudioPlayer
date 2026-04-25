#include "fileimporter.h"
#include <QtConcurrent>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QDir>
#include <QProcess>
#include <QCoreApplication>
#include <QDebug>

FileImporter::FileImporter(QObject *parent)
    : QObject(parent)
{
    m_watcher = new QFutureWatcher<QStringList>(this);
    connect(m_watcher, &QFutureWatcher<QStringList>::finished, this, &FileImporter::onValidationFinished);
}

void FileImporter::cancel()
{
    if (m_watcher->isRunning()) {
        m_watcher->cancel();
    }
}

void FileImporter::importFiles(const QList<QUrl> &urls)
{
    emit importStarted();

    // Extract local paths
    QStringList paths;
    for (const QUrl &url : urls) {
        if (url.isLocalFile()) {
            paths.append(url.toLocalFile());
        }
    }

    if (paths.isEmpty()) {
        emit importFinished();
        return;
    }

    // Run validation in background
    QFuture<QStringList> future = QtConcurrent::run([paths]() {
        QStringList validFiles;
        QMimeDatabase mimeDb;
        QStringList allowedExtensions = { "mp3", "wav", "ogg", "flac", "m4a", "aac", "wma" };

        for (const QString &path : paths) {
            QFileInfo fi(path);
            if (!fi.exists() || !fi.isFile()) continue;

            // Check Extension
            if (allowedExtensions.contains(fi.suffix().toLower())) {
                 validFiles.append(path);
                 continue;
            }

            // Check MimeType (Slower but more accurate)
            QMimeType mime = mimeDb.mimeTypeForFile(path);
            if (mime.name().startsWith("audio/")) {
                 validFiles.append(path);
            }
        }
        return validFiles;
    });

    m_watcher->setFuture(future);
}

void FileImporter::importLocalFiles(const QStringList &paths)
{
    // Reuse implicit logic if needed, or implement direct validation
    // For now, MainWindow usually has URLs from Drops.
    // If we support "Open File" dialog, we might use this.
    // Implementation: Just wrap paths in URLs and call above? Or separate logic.
    // Let's keep it simple: Validate paths directly.
    // Reuse the concurrent logic? Yes.
    
    QList<QUrl> urls;
    for(const QString &p : paths) {
        urls.append(QUrl::fromLocalFile(p));
    }
    importFiles(urls);
}


void FileImporter::onValidationFinished()
{
    QStringList result = m_watcher->result();
    
    // Note: If we had conversion logic (ffmpeg), it would be chained here.
    // Currently the logic in MainWindow did validation only in the first pass.
    // The previous code had a commented out block for conversion if "convert mode" was on.
    // We are implementing the CLEAN logic: Just return valid files.
    // Conversion is a separate feature handled by AudioConverter dialog usually.
    // If auto-convert on import is needed later, we add it here.
    
    if (!result.isEmpty()) {
        emit filesReady(result);
    }
    
    emit importFinished();
}
