#include "audioconverter.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QComboBox>
#include <QProgressBar>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>

AudioConverter::AudioConverter(QWidget *parent)
    : QDialog(parent)
    , m_process(new QProcess(this))
{
    setWindowTitle("音频格式转换");
    setMinimumWidth(500);
    setModal(true);
    
    // Dark mode styling
    setStyleSheet(
        "QDialog { background-color: #1c1c1e; }"
        "QLabel { color: white; }"
        "QLineEdit { background-color: #2c2c2e; color: white; border: 1px solid #48484a; border-radius: 6px; padding: 6px; }"
        "QComboBox { background-color: #2c2c2e; color: white; border: 1px solid #48484a; border-radius: 6px; padding: 6px; }"
        "QComboBox::drop-down { border: none; }"
        "QComboBox QAbstractItemView { background-color: #2c2c2e; color: white; selection-background-color: #48484a; }"
        "QPushButton { background-color: #48484a; color: white; border: none; border-radius: 8px; padding: 8px 16px; }"
        "QPushButton:hover { background-color: #5a5a5c; }"
        "QPushButton:pressed { background-color: #3a3a3c; }"
        "QPushButton:disabled { background-color: #2c2c2e; color: #636366; }"
        "QProgressBar { background-color: #2c2c2e; border: 1px solid #48484a; border-radius: 6px; text-align: center; color: white; }"
        "QProgressBar::chunk { background-color: #34c759; border-radius: 5px; }"
    );
    
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    
    // Input file row
    QHBoxLayout *inputLayout = new QHBoxLayout();
    QLabel *inputLabel = new QLabel("输入文件:", this);
    inputLabel->setMinimumWidth(70);
    m_inputEdit = new QLineEdit(this);
    m_inputEdit->setReadOnly(true);
    m_inputEdit->setPlaceholderText("选择要转换的音频文件...");
    QPushButton *browseInputBtn = new QPushButton("浏览", this);
    connect(browseInputBtn, &QPushButton::clicked, this, &AudioConverter::onBrowseInput);
    inputLayout->addWidget(inputLabel);
    inputLayout->addWidget(m_inputEdit, 1);
    inputLayout->addWidget(browseInputBtn);
    mainLayout->addLayout(inputLayout);
    
    // Output format row
    QHBoxLayout *formatLayout = new QHBoxLayout();
    QLabel *formatLabel = new QLabel("输出格式:", this);
    formatLabel->setMinimumWidth(70);
    m_formatCombo = new QComboBox(this);
    m_formatCombo->addItems({"MP3", "WAV", "FLAC", "AAC", "OGG", "M4A"});
    connect(m_formatCombo, &QComboBox::currentTextChanged, this, [this]{ updateOutputPath(); });
    
    QLabel *qualityLabel = new QLabel("质量:", this);
    m_qualityCombo = new QComboBox(this);
    m_qualityCombo->addItems({"高 (320kbps)", "中 (192kbps)", "低 (128kbps)"});
    
    formatLayout->addWidget(formatLabel);
    formatLayout->addWidget(m_formatCombo);
    formatLayout->addSpacing(20);
    formatLayout->addWidget(qualityLabel);
    formatLayout->addWidget(m_qualityCombo);
    formatLayout->addStretch();
    mainLayout->addLayout(formatLayout);
    
    // Output file row
    QHBoxLayout *outputLayout = new QHBoxLayout();
    QLabel *outputLabel = new QLabel("输出文件:", this);
    outputLabel->setMinimumWidth(70);
    m_outputEdit = new QLineEdit(this);
    m_outputEdit->setPlaceholderText("自动生成或手动选择...");
    QPushButton *browseOutputBtn = new QPushButton("浏览", this);
    connect(browseOutputBtn, &QPushButton::clicked, this, &AudioConverter::onBrowseOutput);
    outputLayout->addWidget(outputLabel);
    outputLayout->addWidget(m_outputEdit, 1);
    outputLayout->addWidget(browseOutputBtn);
    mainLayout->addLayout(outputLayout);
    
    // Progress bar
    m_progressBar = new QProgressBar(this);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setVisible(false);
    mainLayout->addWidget(m_progressBar);
    
    // Status label
    m_statusLabel = new QLabel("", this);
    m_statusLabel->setStyleSheet("color: #8e8e93;");
    mainLayout->addWidget(m_statusLabel);
    
    // Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    m_convertBtn = new QPushButton("开始转换", this);
    m_convertBtn->setStyleSheet("QPushButton { background-color: #34c759; font-weight: bold; }");
    connect(m_convertBtn, &QPushButton::clicked, this, &AudioConverter::onConvert);
    
    m_closeBtn = new QPushButton("关闭", this);
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    
    buttonLayout->addWidget(m_convertBtn);
    buttonLayout->addWidget(m_closeBtn);
    mainLayout->addLayout(buttonLayout);
    
    // Process connections
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &AudioConverter::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred, this, &AudioConverter::onProcessError);
    connect(m_process, &QProcess::readyReadStandardError, this, &AudioConverter::onReadOutput);
}

void AudioConverter::setInputFile(const QString &filePath)
{
    m_inputFile = filePath;
    m_inputEdit->setText(filePath);
    updateOutputPath();
}

void AudioConverter::onBrowseInput()
{
    QString file = QFileDialog::getOpenFileName(this, "选择音频文件", QString(),
        "音频文件 (*.mp3 *.wav *.flac *.aac *.ogg *.m4a *.wma *.aiff *.ape);;所有文件 (*)");
    if (!file.isEmpty()) {
        setInputFile(file);
    }
}

void AudioConverter::onBrowseOutput()
{
    QString ext = m_formatCombo->currentText().toLower();
    QString file = QFileDialog::getSaveFileName(this, "保存转换后的文件", m_outputEdit->text(),
        QString("%1 文件 (*.%2)").arg(m_formatCombo->currentText()).arg(ext));
    if (!file.isEmpty()) {
        if (!file.endsWith("." + ext, Qt::CaseInsensitive)) {
            file += "." + ext;
        }
        m_outputEdit->setText(file);
    }
}

void AudioConverter::updateOutputPath()
{
    if (m_inputFile.isEmpty()) return;
    
    QFileInfo fi(m_inputFile);
    QString ext = m_formatCombo->currentText().toLower();
    QString outputPath = fi.absolutePath() + "/" + fi.completeBaseName() + "_converted." + ext;
    m_outputEdit->setText(outputPath);
}

QString AudioConverter::getFfmpegPath()
{
    // Look for ffmpeg in 3rdparty/ffmpeg/bin relative to app
    QString appDir = QCoreApplication::applicationDirPath();
    QString ffmpegPath = appDir + "/3rdparty/ffmpeg/bin/ffmpeg.exe";
    
    if (QFileInfo::exists(ffmpegPath)) {
        return ffmpegPath;
    }
    
    // Try parent directory (when running from build folder)
    ffmpegPath = appDir + "/../3rdparty/ffmpeg/bin/ffmpeg.exe";
    if (QFileInfo::exists(ffmpegPath)) {
        return QFileInfo(ffmpegPath).absoluteFilePath();
    }
    
    // Try source directory
    ffmpegPath = appDir + "/../../3rdparty/ffmpeg/bin/ffmpeg.exe";
    if (QFileInfo::exists(ffmpegPath)) {
        return QFileInfo(ffmpegPath).absoluteFilePath();
    }
    
    return QString(); // Not found
}

void AudioConverter::onConvert()
{
    if (m_inputFile.isEmpty()) {
        QMessageBox::warning(this, "错误", "请先选择输入文件。");
        return;
    }
    
    m_outputFile = m_outputEdit->text();
    if (m_outputFile.isEmpty()) {
        QMessageBox::warning(this, "错误", "请指定输出文件。");
        return;
    }
    
    QString ffmpeg = getFfmpegPath();
    if (ffmpeg.isEmpty()) {
        QMessageBox::critical(this, "错误", 
            "找不到 FFmpeg。\n请确保 3rdparty/ffmpeg/bin/ffmpeg.exe 存在。");
        return;
    }
    
    // Build FFmpeg command
    QStringList args;
    args << "-y";  // Overwrite output
    args << "-i" << m_inputFile;
    
    // Quality settings based on format
    QString format = m_formatCombo->currentText().toLower();
    int qualityIndex = m_qualityCombo->currentIndex();
    int bitrate = qualityIndex == 0 ? 320 : (qualityIndex == 1 ? 192 : 128);
    
    if (format == "mp3") {
        args << "-codec:a" << "libmp3lame";
        args << "-b:a" << QString::number(bitrate) + "k";
    } else if (format == "wav") {
        args << "-codec:a" << "pcm_s16le";
    } else if (format == "flac") {
        args << "-codec:a" << "flac";
        args << "-compression_level" << "8";
    } else if (format == "aac" || format == "m4a") {
        args << "-codec:a" << "aac";
        args << "-b:a" << QString::number(bitrate) + "k";
    } else if (format == "ogg") {
        args << "-codec:a" << "libvorbis";
        args << "-b:a" << QString::number(bitrate) + "k";
    }
    
    args << m_outputFile;
    
    // Start conversion
    m_convertBtn->setEnabled(false);
    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0); // Indeterminate
    m_statusLabel->setText("正在转换...");
    
    m_process->start(ffmpeg, args);
}

void AudioConverter::onProcessFinished(int exitCode, QProcess::ExitStatus status)
{
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(100);
    m_convertBtn->setEnabled(true);
    
    if (status == QProcess::NormalExit && exitCode == 0) {
        m_success = true;
        m_statusLabel->setText("✓ 转换成功!");
        m_statusLabel->setStyleSheet("color: #34c759;");
        QMessageBox::information(this, "成功", 
            QString("文件已转换:\n%1").arg(m_outputFile));
    } else {
        m_success = false;
        m_statusLabel->setText("✗ 转换失败");
        m_statusLabel->setStyleSheet("color: #ff453a;");
    }
}

void AudioConverter::onProcessError(QProcess::ProcessError error)
{
    Q_UNUSED(error);
    m_convertBtn->setEnabled(true);
    m_progressBar->setVisible(false);
    m_statusLabel->setText("✗ 进程错误");
    m_statusLabel->setStyleSheet("color: #ff453a;");
    QMessageBox::critical(this, "错误", "FFmpeg 进程启动失败。");
}

void AudioConverter::onReadOutput()
{
    // Could parse FFmpeg output for progress, but it's complex
    // For now, just keep indeterminate progress
    QString output = m_process->readAllStandardError();
    // qDebug() << output; // For debugging
}
