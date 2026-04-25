#ifndef AUDIOCONVERTER_H
#define AUDIOCONVERTER_H

#include <QDialog>
#include <QProcess>

class QComboBox;
class QProgressBar;
class QPushButton;
class QLabel;
class QLineEdit;

class AudioConverter : public QDialog
{
    Q_OBJECT

public:
    explicit AudioConverter(QWidget *parent = nullptr);
    
    void setInputFile(const QString &filePath);
    QString getOutputFile() const { return m_outputFile; }
    bool wasSuccessful() const { return m_success; }

private slots:
    void onBrowseInput();
    void onBrowseOutput();
    void onConvert();
    void onProcessFinished(int exitCode, QProcess::ExitStatus status);
    void onProcessError(QProcess::ProcessError error);
    void onReadOutput();

private:
    QString getFfmpegPath();
    void updateOutputPath();
    
    QLineEdit *m_inputEdit;
    QLineEdit *m_outputEdit;
    QComboBox *m_formatCombo;
    QComboBox *m_qualityCombo;
    QProgressBar *m_progressBar;
    QPushButton *m_convertBtn;
    QPushButton *m_closeBtn;
    QLabel *m_statusLabel;
    
    QProcess *m_process;
    QString m_inputFile;
    QString m_outputFile;
    bool m_success = false;
};

#endif // AUDIOCONVERTER_H
