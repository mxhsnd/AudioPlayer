#include "settingspage.h"
#include "toggleswitch.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QFrame>
#include <QPushButton>
#include <QSpinBox>
#include <QComboBox>

SettingsPage::SettingsPage(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("设置");
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint); // Remove '?' button
    setFixedWidth(350); // Compact-ish
    
    setupUi();
}

void SettingsPage::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(20, 30, 20, 30);
    
    // --- Group 1: Toggles ---
    
    // Concurrent
    m_tglConcurrent = new ToggleSwitch(this);
    connect(m_tglConcurrent, &ToggleSwitch::toggled, this, &SettingsPage::concurrentModeChanged);
    mainLayout->addWidget(createToggleRow("同时播放", m_tglConcurrent));
    
    // Archive
    m_tglArchive = new ToggleSwitch(this);
    connect(m_tglArchive, &ToggleSwitch::toggled, this, &SettingsPage::archiveModeChanged);
    mainLayout->addWidget(createToggleRow("归档模式", m_tglArchive));
    
    // Restart
    m_tglRestart = new ToggleSwitch(this);
    connect(m_tglRestart, &ToggleSwitch::toggled, this, &SettingsPage::restartModeChanged);
    mainLayout->addWidget(createToggleRow("从头播放", m_tglRestart));
    
    // Sort
    m_tglSort = new ToggleSwitch(this);
    connect(m_tglSort, &ToggleSwitch::toggled, this, &SettingsPage::sortModeChanged);
    mainLayout->addWidget(createToggleRow("按钮排序", m_tglSort));
    
    // Separator
    QFrame *line = new QFrame(this);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet("color: #DDD;");
    mainLayout->addWidget(line);
    
    // Theme mode disabled - app is now locked to dark mode
    m_themeCombo = nullptr;
    
    // Separator 2
    QFrame *lineTh = new QFrame(this);
    lineTh->setFrameShape(QFrame::HLine);
    lineTh->setFrameShadow(QFrame::Sunken);
    lineTh->setStyleSheet("color: #DDD;");
    mainLayout->addWidget(lineTh);
    
    // --- Group 3: Volume ---
    QLabel *vTitle = new QLabel("全局音量", this);
    QFont f = vTitle->font();
    f.setBold(true);
    f.setPointSize(10);
    vTitle->setFont(f);
    mainLayout->addWidget(vTitle);
    
    QHBoxLayout *volLayout = new QHBoxLayout();
    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_volumeSlider->setRange(0, 100);
    
    m_volumeLabel = new QLabel("100%", this);
    m_volumeLabel->setFixedWidth(35);
    m_volumeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    
    connect(m_volumeSlider, &QSlider::valueChanged, this, [this](int val){
        m_volumeLabel->setText(QString::number(val) + "%");
        emit volumeChanged(val);
    });
    
    volLayout->addWidget(m_volumeSlider);
    volLayout->addWidget(m_volumeLabel);
    
    mainLayout->addLayout(volLayout);
    
    // --- Group 3: Fade Duration ---
    QFrame *line2 = new QFrame(this);
    line2->setFrameShape(QFrame::HLine);
    line2->setFrameShadow(QFrame::Sunken);
    line2->setStyleSheet("color: #DDD;");
    mainLayout->addWidget(line2);
    
    QLabel *fadeTitle = new QLabel("渐弱停止时长", this);
    QFont fadeFont = fadeTitle->font();
    fadeFont.setBold(true);
    fadeFont.setPointSize(10);
    fadeTitle->setFont(fadeFont);
    mainLayout->addWidget(fadeTitle);
    
    QHBoxLayout *fadeLayout = new QHBoxLayout();
    m_fadeDurationSpinner = new QSpinBox(this);
    m_fadeDurationSpinner->setRange(1, 30);
    m_fadeDurationSpinner->setValue(2);
    m_fadeDurationSpinner->setSuffix(" 秒");
    connect(m_fadeDurationSpinner, QOverload<int>::of(&QSpinBox::valueChanged), this, &SettingsPage::fadeDurationChanged);
    fadeLayout->addWidget(m_fadeDurationSpinner);
    fadeLayout->addStretch();
    mainLayout->addLayout(fadeLayout);
    
    // Opacity slider disabled for now (locked at 80%)
    // UI transparency will only affect tab content area
    m_opacitySlider = nullptr;
    m_opacityLabel = nullptr;
    
    // --- Group 5: Utility Buttons ---
    QFrame *line3 = new QFrame(this);
    line3->setFrameShape(QFrame::HLine);
    line3->setFrameShadow(QFrame::Sunken);
    line3->setStyleSheet("color: #DDD;");
    mainLayout->addWidget(line3);
    
    QLabel *toolsTitle = new QLabel("工具", this);
    QFont toolsFont = toolsTitle->font();
    toolsFont.setBold(true);
    toolsFont.setPointSize(10);
    toolsTitle->setFont(toolsFont);
    mainLayout->addWidget(toolsTitle);
    
    QPushButton *btnLog = new QPushButton("打开日志文件夹", this);
    btnLog->setStyleSheet("QPushButton { padding: 8px; border-radius: 8px; }");
    connect(btnLog, &QPushButton::clicked, this, &SettingsPage::openLogRequested);
    mainLayout->addWidget(btnLog);
    
    QPushButton *btnHistory = new QPushButton("显示播放历史", this);
    btnHistory->setStyleSheet("QPushButton { padding: 8px; border-radius: 8px; }");
    connect(btnHistory, &QPushButton::clicked, this, &SettingsPage::showHistoryRequested);
    mainLayout->addWidget(btnHistory);
    
    mainLayout->addStretch();
}

QWidget* SettingsPage::createToggleRow(const QString &text, ToggleSwitch *sw)
{
    QWidget *w = new QWidget(this);
    QHBoxLayout *h = new QHBoxLayout(w);
    h->setContentsMargins(0, 5, 0, 5);
    
    QLabel *lbl = new QLabel(text, w);
    QFont f = lbl->font();
    f.setPointSize(10);
    lbl->setFont(f);
    
    h->addWidget(lbl);
    h->addStretch();
    h->addWidget(sw);
    
    return w;
}

// Initializers (Force layout update without signal if needed, but here we usually want signals off? 
// Actually if we open logic syncs, we might not want to re-trigger main window signals round-trip.
// For now simple setChecked which emits signal. Main window slots should handle re-set gracefully (idempotent).)
// Better: Block signals during init

void SettingsPage::setConcurrentMode(bool val) { m_tglConcurrent->blockSignals(true); m_tglConcurrent->setChecked(val); m_tglConcurrent->blockSignals(false); }
void SettingsPage::setArchiveMode(bool val) { m_tglArchive->blockSignals(true); m_tglArchive->setChecked(val); m_tglArchive->blockSignals(false); }
void SettingsPage::setRestartMode(bool val) { m_tglRestart->blockSignals(true); m_tglRestart->setChecked(val); m_tglRestart->blockSignals(false); }
void SettingsPage::setSortMode(bool val) { m_tglSort->blockSignals(true); m_tglSort->setChecked(val); m_tglSort->blockSignals(false); }
void SettingsPage::setVolume(int val) { 
    m_volumeSlider->blockSignals(true); 
    m_volumeSlider->setValue(val); 
    m_volumeLabel->setText(QString::number(val) + "%");
    m_volumeSlider->blockSignals(false); 
}
void SettingsPage::setFadeDuration(int val) {
    m_fadeDurationSpinner->blockSignals(true);
    m_fadeDurationSpinner->setValue(val);
    m_fadeDurationSpinner->blockSignals(false);
}
void SettingsPage::setThemeMode(int mode) {
    if (!m_themeCombo) return; // Theme is disabled
    m_themeCombo->blockSignals(true);
    m_themeCombo->setCurrentIndex(mode);
    m_themeCombo->blockSignals(false);
}
void SettingsPage::setUiOpacity(int val) {
    if (!m_opacitySlider) return; // Slider is disabled/null
    m_opacitySlider->blockSignals(true);
    m_opacitySlider->setValue(val);
    m_opacityLabel->setText(QString::number(val) + "%");
    m_opacitySlider->blockSignals(false);
}
