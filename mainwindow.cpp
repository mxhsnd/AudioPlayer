#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "sound.h"
#include "soundbutton.h"
#include "soundboardwidget.h"
#include "flowlayout.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTabWidget>
#include <QFileDialog>
#include <QScrollArea>
#include <QInputDialog>
#include <QMenu>
#include <QTabBar>
#include <QSlider>
#include <QLabel>
#include <QStyle>
#include <QDockWidget>
#include <QListWidget>
#include <QStatusBar>
#include <QDebug>
#include <QComboBox>
#include <QTimer>

#include <QMimeData>
#include <QDragEnterEvent>
#include <QPalette>
#include <QPalette>
#include <QLabel>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDir>
#include <QFile>
#include <QDateTime>
#include <QStandardPaths>
#include <QMessageBox>
#include <QDesktopServices>
#include <QTextStream>
#include <QSpinBox>
#include <QMap>
#include <QApplication>
#include <QMenu>
#include <QInputDialog> // New
#include <QProcess>     // New
#include <QtConcurrent> // New
#include <QFuture>      // New
#include <QFutureWatcher> // New
#include <QMimeData>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QStackedLayout>
#include "settingspage.h"
#include "styledslider.h"
#include "plasmabackground.h"
#include "audioconverter.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_isConcurrentMode(false) // Default Solo (OFF)
    , m_isArchiveMode(false)   // Default OFF
    , m_audioManager(new AudioManager(this))
    , m_projectManager(new ProjectManager(this))
    , m_importer(new FileImporter(this))
{
    ui->setupUi(this);
    setAcceptDrops(true); // Enable drag and drop
    
    // Save original system palette before any theme changes
    m_originalPalette = QApplication::palette();
    
    // --- 【新增】拖拽提示背景层 ---
    dragOverlay = new QLabel("", this); // 背景层不需要文字
    dragOverlay->setStyleSheet("background-color: rgba(240, 240, 240, 0.03); border: 2px dashed #999;");
    dragOverlay->hide();

    // --- 【新增】拖拽提示文字层 ---
    dragTextOverlay = new QLabel("拖动导入", this); // Drag to Import (ZH)
    dragTextOverlay->setAlignment(Qt::AlignCenter);
    // 背景透明，文字完全不透明 (Alpha 1.0)
    dragTextOverlay->setStyleSheet("background-color: transparent; font-size: 30px; color: rgba(0, 0, 0, 1.0); font-weight: bold;");
    dragTextOverlay->hide(); // 默认隐藏
    
    // --- 导入中提示背景层 ---
    importOverlay = new QLabel("", this);
    importOverlay->setStyleSheet("background-color: rgba(0, 0, 0, 0.3);");
    importOverlay->hide();
    
    // --- 导入中提示文字层 ---
    importTextOverlay = new QLabel("导入中...", this);
    importTextOverlay->setAlignment(Qt::AlignCenter);
    importTextOverlay->setStyleSheet("background-color: transparent; font-size: 30px; color: white; font-weight: bold;");
    importTextOverlay->hide();
    
    setupUi();
    setWindowTitle("AudioPlayer");
    
    // Support loading icon from file (allows user replacement)
    QString appDir = QCoreApplication::applicationDirPath();
    QString iconPath = appDir + "/app_icon.svg";
    if (!QFile::exists(iconPath)) {
        iconPath = appDir + "/app_icon.png";
    }
    if (!QFile::exists(iconPath)) {
        iconPath = appDir + "/app_icon.ico";
    }
    
    if (QFile::exists(iconPath)) {
        setWindowIcon(QIcon(iconPath));
    } else {
        setWindowIcon(style()->standardIcon(QStyle::SP_MediaVolume));
    }
    
    // Initialize logging
    logMessage("Application started.");
    
    // --- Warm up multimedia engine in background thread ---
    // This preloads FFmpeg plugins so first import is fast
    auto future = QtConcurrent::run([]() {
        // Create dummy player to trigger plugin loading
        QMediaPlayer dummyPlayer;
        QAudioOutput dummyOutput;
        dummyPlayer.setAudioOutput(&dummyOutput);
        // Just creating these objects loads the FFmpeg DLLs
        // They will be destroyed when this lambda ends
    });
    Q_UNUSED(future);
    logMessage("Multimedia engine warming up in background...");
    // --- Auto-Save Init ---
    // Delegated to ProjectManager
    connect(m_projectManager, &ProjectManager::autoSaveRequested, this, &MainWindow::autoSave);
    m_projectManager->setAutoSaveInterval(60000);
    m_projectManager->startAutoSave();
    
    // --- File Importer Init ---
    connect(m_importer, &FileImporter::importStarted, this, [this](){
        // Show "Importing..." overlay
        importOverlay->resize(this->size());
        importTextOverlay->resize(this->size()); 
        importTextOverlay->setText("导入中...");
        fadeInOverlay(importOverlay);
        fadeInOverlay(importTextOverlay);
    });
    
    connect(m_importer, &FileImporter::filesReady, this, [this](const QStringList &files){
        if (files.isEmpty()) {
            logMessage("No valid media files found.");
            return;
        }
        
        logMessage("Validation complete. " + QString::number(files.size()) + " valid file(s). Creating UI...");
        m_pendingImports.append(files);
        processNextImport();
    });
    
    connect(m_importer, &FileImporter::importFinished, this, [this](){
        // Let processNextImport handle overlay hiding if pending exists
        // If pending is empty (e.g. no valid files), hide immediately
        if (m_pendingImports.isEmpty()) {
            fadeOutOverlay(importOverlay);
            fadeOutOverlay(importTextOverlay);
        }
    });
    
    // Restore Previous Session
    QTimer::singleShot(100, this, &MainWindow::loadAutoSave); // Delay slightly to ensure UI ready
    
    // Default window size (modify here to change)
    resize(880, 650);
}

MainWindow::~MainWindow()
{
    logMessage("Application closing.");
    
    // Save log to file
    QString logDir = QCoreApplication::applicationDirPath() + "/logs";
    QDir().mkpath(logDir);
    QString logFileName = logDir + "/log_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".txt";
    QFile logFile(logFileName);
    if (logFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&logFile);
        for (const QString &line : m_logBuffer) {
            out << line << "\n";
        }
        logFile.close();
    }
    
    // Audio Manager handles sound deletion (as a child of MW or explicitly)
    // m_sounds list logic was here: qDeleteAll(m_sounds);
    // Now m_audioManager destructor handles cleanup (via qDeleteAll in clearAll) or explicit call
    m_audioManager->clearAll(); 
    
    delete ui;
}
void MainWindow::setupUi()
{
    // === 4-Layer Background Architecture ===
    // Layer 1 (Bottom): Solid background color (black in dark mode, white in light mode)
    // Layer 2: Centered logo image (app_icon.png - can be changed)
    // Layer 3: Same solid color as Layer 1, but 80% transparent (alpha = 51, showing 20% of color)
    // Layer 4 (Top): All UI components - fully opaque, no transparency
    
    bool isDarkMode = QApplication::palette().color(QPalette::Window).lightness() < 128;
    
    // === Layer 1: Solid Background ===
    QWidget *centralWidget = new QWidget(this);
    centralWidget->setAutoFillBackground(true);
    // Set solid background color
    QPalette bgPalette = centralWidget->palette();
    if (isDarkMode) {
        bgPalette.setColor(QPalette::Window, QColor(28, 28, 30)); // Dark mode black
    } else {
        bgPalette.setColor(QPalette::Window, QColor(255, 255, 255)); // Light mode white
    }
    centralWidget->setPalette(bgPalette);
    setCentralWidget(centralWidget);
    
    // Create stacked layout (layers on top of each other)
    QStackedLayout *stackedLayout = new QStackedLayout(centralWidget);
    stackedLayout->setStackingMode(QStackedLayout::StackAll);
    
    // === Layer 0.5: Dynamic Plasma Background (smooth color diffusion) ===
    PlasmaBackground *plasmaLayer = new PlasmaBackground(centralWidget);
    plasmaLayer->setAttribute(Qt::WA_TransparentForMouseEvents);
    // Set plasma opacity to 1/255 (almost invisible)
    QGraphicsOpacityEffect *plasmaOpacity = new QGraphicsOpacityEffect(plasmaLayer);
    plasmaOpacity->setOpacity(1.0 / 255.0); // ← 改这里调整彩色背景透明度
    plasmaLayer->setGraphicsEffect(plasmaOpacity);
    plasmaLayer->start(); // Start the animation
    stackedLayout->addWidget(plasmaLayer);
    
    // === Layer 2: Background Logo (centered, can be changed frequently) ===
    m_bgLogoLabel = new QLabel(centralWidget);
    m_bgLogoLabel->setAlignment(Qt::AlignCenter);
    QString logoPath = QCoreApplication::applicationDirPath() + "/app_icon.png";
    QPixmap logoPix(logoPath);
    if (!logoPix.isNull()) {
        m_bgLogoLabel->setPixmap(logoPix);
    }
    m_bgLogoLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_bgLogoLabel->setStyleSheet("background: transparent;");
    // Set logo opacity to 50/255 (about 20%)
    QGraphicsOpacityEffect *logoOpacity = new QGraphicsOpacityEffect(m_bgLogoLabel);
    logoOpacity->setOpacity(50.0 / 255.0);
    m_bgLogoLabel->setGraphicsEffect(logoOpacity);
    stackedLayout->addWidget(m_bgLogoLabel);
    
    // === Layer 3: Semi-transparent overlay (80% transparent = 20% opaque, alpha = 51) ===
    // This dims the logo slightly while still showing it through
    QLabel *overlayLayer = new QLabel(centralWidget);
    overlayLayer->setAttribute(Qt::WA_TransparentForMouseEvents);
    // 80% transparent = 20% opaque = alpha 51 (255 * 0.2)
    if (isDarkMode) {
        overlayLayer->setStyleSheet("background: rgba(28, 28, 30, 255);"); // Dark mode: 80% transparent black
    } else {
        overlayLayer->setStyleSheet("background: rgba(255, 255, 255, 255);"); // Light mode: 80% transparent white
    }
    stackedLayout->addWidget(overlayLayer);
    
    // === Layer 4: Content Widget (all UI - fully opaque) ===
    m_contentWidget = new QWidget(centralWidget);
    m_contentWidget->setAutoFillBackground(false);
    m_contentWidget->setAttribute(Qt::WA_TranslucentBackground); // Transparent bg so layers below show
    
    stackedLayout->addWidget(m_contentWidget);
    stackedLayout->setCurrentWidget(m_contentWidget);
    
    QVBoxLayout *mainLayout = new QVBoxLayout(m_contentWidget);

    // isDarkMode already declared above
    
    // Unified button style with 12px border-radius (matching SoundButton aesthetic)
    QString toggleStyle;
    QString normalBtnStyle;
    if (isDarkMode) {
        toggleStyle = "QPushButton { background-color: #48484a; color: white; border: none; border-radius: 12px; padding: 8px 14px; }"
                      "QPushButton:checked { background-color: #34c759; font-weight: bold; }"
                      "QPushButton:hover { background-color: #5a5a5c; }";
        normalBtnStyle = "QPushButton { background-color: #48484a; color: white; border: none; border-radius: 12px; padding: 8px 14px; }"
                         "QPushButton:hover { background-color: #5a5a5c; }";
    } else {
        toggleStyle = "QPushButton { background-color: #ffffff; color: #1c1c1e; border: 1px solid #d1d1d6; border-radius: 12px; padding: 8px 14px; }"
                      "QPushButton:checked { background-color: #34c759; color: white; border: none; font-weight: bold; }"
                      "QPushButton:hover { background-color: #f2f2f7; }";
        normalBtnStyle = "QPushButton { background-color: #ffffff; color: #1c1c1e; border: 1px solid #d1d1d6; border-radius: 12px; padding: 8px 14px; }"
                         "QPushButton:hover { background-color: #f2f2f7; }";
    }
    
    // --- Top Toolbar Container (Opaque) ---
    QWidget *topToolbarContainer = new QWidget(m_contentWidget);
    topToolbarContainer->setAutoFillBackground(true);
    QHBoxLayout *topToolbarLayout = new QHBoxLayout(topToolbarContainer);
    topToolbarLayout->setContentsMargins(10, 10, 10, 5);
    QString stopAllStyle = "QPushButton { background-color: #ff3b30; color: white; border: none; border-radius: 12px; padding: 8px 14px; font-weight: bold; }"
                           "QPushButton:hover { background-color: #ff5544; }";
    
    // Theme button style (for active state)
    QString themeActiveStyle;
    if (isDarkMode) {
        themeActiveStyle = "QPushButton { background-color: #34c759; color: white; border: none; border-radius: 12px; padding: 8px 14px; font-weight: bold; }";
    } else {
        themeActiveStyle = "QPushButton { background-color: #34c759; color: white; border: none; border-radius: 12px; padding: 8px 14px; font-weight: bold; }";
    }

    // Toolbar - Left side: Save Config, Add Audio
    m_btnSave = new QPushButton("保存配置", this);
    m_btnSave->setStyleSheet(normalBtnStyle);
    connect(m_btnSave, &QPushButton::clicked, this, &MainWindow::onSaveProject);

    QPushButton *btnAdd = new QPushButton("添加音频", this);
    btnAdd->setStyleSheet(normalBtnStyle);
    connect(btnAdd, &QPushButton::clicked, this, &MainWindow::onAddSoundClicked);

    // Fade Out button (duration now in settings)
    m_btnFadeOut = new QPushButton("渐弱停止", this);
    m_btnFadeOut->setStyleSheet(normalBtnStyle);
    m_fadeOutDuration = new QSpinBox(this); // Hidden, controlled by settings
    m_fadeOutDuration->setRange(1, 30);
    m_fadeOutDuration->setValue(2);
    m_fadeOutDuration->hide(); // Not shown in main UI
    connect(m_btnFadeOut, &QPushButton::clicked, this, &MainWindow::onFadeOutStopClicked);

    // Toggle buttons (right side)
    m_btnArchive = new QPushButton("归档模式", this);
    m_btnArchive->setCheckable(true);
    m_btnArchive->setChecked(m_isArchiveMode);
    connect(m_btnArchive, &QPushButton::toggled, this, &MainWindow::onToggleArchiveMode);
    m_btnArchive->setStyleSheet(toggleStyle);

    m_btnConcurrent = new QPushButton("同时播放", this);
    m_btnConcurrent->setCheckable(true);
    m_btnConcurrent->setChecked(m_isConcurrentMode);
    connect(m_btnConcurrent, &QPushButton::toggled, this, &MainWindow::onToggleConcurrentMode);
    m_btnConcurrent->setStyleSheet(toggleStyle);

    m_btnRestart = new QPushButton("从头播放", this);
    m_btnRestart->setCheckable(true);
    m_btnRestart->setChecked(m_isRestartMode);
    connect(m_btnRestart, &QPushButton::toggled, this, &MainWindow::onToggleRestartMode);
    m_btnRestart->setStyleSheet(toggleStyle);

    m_btnSort = new QPushButton("按钮排序", this);
    m_btnSort->setCheckable(true);
    connect(m_btnSort, &QPushButton::toggled, this, &MainWindow::onToggleSortMode);
    m_btnSort->setStyleSheet(toggleStyle);

    // Format Convert Toggle
    m_btnConvertMode = new QPushButton("格式转换", this);
    m_btnConvertMode->setCheckable(true);
    m_btnConvertMode->setChecked(false);
    connect(m_btnConvertMode, &QPushButton::toggled, this, &MainWindow::onToggleConvertMode);
    m_btnConvertMode->setStyleSheet(toggleStyle);

    // Layout: Left group (Save Config, Settings, Add Audio)
    topToolbarLayout->addWidget(m_btnSave);
    
    // Settings button (text, between Save and Add) - same width as 4-char buttons
    QPushButton *btnSettings = new QPushButton("设置", this);
    btnSettings->setStyleSheet(normalBtnStyle);
    btnSettings->setMinimumWidth(m_btnSave->sizeHint().width()); // Match 4-char button width
    connect(btnSettings, &QPushButton::clicked, this, &MainWindow::onOpenSettings);
    topToolbarLayout->addWidget(btnSettings);
    
    topToolbarLayout->addWidget(btnAdd);
    topToolbarLayout->addStretch();
    
    // Toggle group (right side) - all 5 buttons
    topToolbarLayout->addWidget(m_btnConvertMode);
    topToolbarLayout->addWidget(m_btnConcurrent);
    topToolbarLayout->addWidget(m_btnArchive);
    topToolbarLayout->addWidget(m_btnRestart);
    topToolbarLayout->addWidget(m_btnSort);
    
    mainLayout->addWidget(topToolbarContainer);
    // -------------------------
    
    // --- Middle Controls Container (Opaque) ---
    // Contains Controls (Row 2) and Progress (Row 3)
    QWidget *middleContainer = new QWidget(m_contentWidget);
    middleContainer->setAutoFillBackground(true);
    QVBoxLayout *middleLayout = new QVBoxLayout(middleContainer);
    middleLayout->setContentsMargins(10, 0, 10, 10);
    middleLayout->setSpacing(5);
    
    // Second row: Fade Out, Volume, Stop All
    QHBoxLayout *controlsLayout = new QHBoxLayout();
    
    // Fade Out button 
    controlsLayout->addWidget(m_btnFadeOut);
    
    controlsLayout->addStretch();
    
    QPushButton *btnStopAll = new QPushButton("Stop All", this);
    btnStopAll->setStyleSheet(stopAllStyle);
    connect(btnStopAll, &QPushButton::clicked, this, &MainWindow::onStopAllClicked);

    // Zoom Controls
    QWidget *zoomContainer = new QWidget(this);
    QHBoxLayout *zoomLayout = new QHBoxLayout(zoomContainer);
    zoomLayout->setContentsMargins(0, 0, 0, 0);
    zoomLayout->setSpacing(5);
    QPushButton *btnZoomOut = new QPushButton("-", zoomContainer);
    QPushButton *btnZoomIn = new QPushButton("+", zoomContainer);
    btnZoomOut->setFixedWidth(30);
    btnZoomIn->setFixedWidth(30);
    connect(btnZoomOut, &QPushButton::clicked, this, [this]{ changeZoom(-1); });
    connect(btnZoomIn, &QPushButton::clicked, this, [this]{ changeZoom(1); });
    
    zoomLayout->addWidget(new QLabel("缩放:", zoomContainer));
    zoomLayout->addWidget(btnZoomOut);
    zoomLayout->addWidget(btnZoomIn);

    m_volumeSlider = new StyledSlider(Qt::Horizontal, this);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(100);
    m_volumeSlider->setFixedWidth(150);
    connect(m_volumeSlider, &StyledSlider::valueChanged, this, &MainWindow::onVolumeChanged);
    
    controlsLayout->addWidget(new QLabel("音量:"));
    controlsLayout->addWidget(m_volumeSlider);
    controlsLayout->addSpacing(20);
    controlsLayout->addWidget(btnStopAll);
    
    middleLayout->addLayout(controlsLayout);

    // --- Progress Bar ---
    QHBoxLayout *progressLayout = new QHBoxLayout();
    m_playTimeLabel = new QLabel("00:00 / 00:00", this);
    m_progressBar = new StyledSlider(Qt::Horizontal, this);
    m_progressBar->setEnabled(false); // Disabled until sound selected
    
    // Selector for multi-track control
    m_trackingSelector = new QComboBox(this);
    m_trackingSelector->setMinimumWidth(150);
    // Connect selector
    connect(m_trackingSelector, &QComboBox::activated, this, &MainWindow::onTrackingSelectionChanged);
    
    // Seek logic
    connect(m_progressBar, &StyledSlider::sliderMoved, this, [this](int value){
        if (m_activeSound) m_activeSound->setPosition(value);
    });
    connect(m_progressBar, &StyledSlider::sliderPressed, this, [this]{
        if (m_activeSound) m_activeSound->pause(); // Pause while seeking? Optional
    });
    connect(m_progressBar, &StyledSlider::sliderReleased, this, [this]{
        if (m_activeSound) {
            m_activeSound->setPosition(m_progressBar->value());
            m_activeSound->play();
        }
    });

    // Progress bar layout: Selector, Progress Bar, Time Label
    // Align right edge with volume slider (Stop All button is ~80px, spacing 20)
    progressLayout->addWidget(m_trackingSelector);
    progressLayout->addWidget(m_progressBar);
    progressLayout->addWidget(m_playTimeLabel);
    progressLayout->addSpacing(100); // Align with volume row's Stop All button
    
    middleLayout->addLayout(progressLayout);
    mainLayout->addWidget(middleContainer);
    
    // Tab Widget - Modern pill-style tabs with clean separation
    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setTabsClosable(false);
    m_tabWidget->setStyleSheet(
        // Content pane - rounded border
        "QTabWidget::pane { "
        "  background: transparent; "
        "  border: 1px solid #48484a; "
        "  border-top: 2px solid #48484a; "
        "  border-radius: 12px; "
        "  margin-top: 0px; "
        "  padding: 8px; "
        "}"
        // Tab bar container
        "QTabBar { "
        "  background: transparent; "
        "}"
        // Individual tabs - pill style
        "QTabBar::tab { "
        "  background: #2c2c2e; "
        "  color: #8e8e93; "
        "  border: 1px solid #48484a; "
        "  border-bottom: none; "
        "  border-radius: 8px 8px 0 0; "
        "  padding: 8px 16px; "
        "  margin-right: 2px; "
        "  min-width: 60px; "
        "}"
        // Hover state
        "QTabBar::tab:hover { "
        "  background: #3a3a3c; "
        "  color: #ffffff; "
        "}"
        // Selected tab - bright and prominent
        "QTabBar::tab:selected { "
        "  background: #48484a; "
        "  color: #ffffff; "
        "  border-color: #636366; "
        "  font-weight: bold; "
        "}"
        // Scroll area styling
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
    );
    // NO opacity effect - buttons should be fully opaque
    
    // Initialize Tabs: "面板1" and "+"
    addTabWithBoard("面板1");
    // Add Dummy "+" Tab
    m_tabWidget->addTab(new QWidget(), "+");
    
    connect(m_tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);
    
    // Context Menu for Tabs
    m_tabWidget->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tabWidget->tabBar(), &QTabWidget::customContextMenuRequested, this, &MainWindow::onTabContextMenu);
    
    m_tabWidget->setCornerWidget(zoomContainer, Qt::TopRightCorner); // Set Zoom to corner
    
    mainLayout->addWidget(m_tabWidget);
    
    // Playlist Dock
    m_playlistDock = new QDockWidget("播放列表 / 历史", this); // Playlist/History (ZH)
    m_playlistDock->setAllowedAreas(Qt::RightDockWidgetArea | Qt::LeftDockWidgetArea);
    m_playlistList = new QListWidget(m_playlistDock);
    m_playlistDock->setWidget(m_playlistList);
    addDockWidget(Qt::RightDockWidgetArea, m_playlistDock);
    m_playlistDock->hide(); // Hide by default as requested
    
    connect(m_playlistList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item){
        // Find sound and play
        int index = m_playlistList->row(item);
        auto allSounds = m_audioManager->getAllSounds();
        if (index >= 0 && index < allSounds.size()) {
            allSounds[index]->play();
        }
    });

    // Level Timer (30 FPS)
    m_levelTimer = new QTimer(this);
    connect(m_levelTimer, &QTimer::timeout, this, &MainWindow::updateAudioLevels);
    m_levelTimer->start(33); 
    
    // --- Apply initial slider dark mode based on current theme ---
    bool isDark = m_originalPalette.color(QPalette::Window).lightness() < 128;
    if (m_progressBar) m_progressBar->setDarkMode(isDark);
    if (m_volumeSlider) m_volumeSlider->setDarkMode(isDark);
    
    resize(870, 650); // Default Size
}



FlowLayout* MainWindow::getCurrentGridLayout()
{
    QScrollArea *currentScroll = qobject_cast<QScrollArea*>(m_tabWidget->currentWidget());
    if (!currentScroll) return nullptr;
    
    QWidget *container = currentScroll->widget();
    if (!container) return nullptr;
    
    return static_cast<FlowLayout*>(container->layout());
}

void MainWindow::onAddSoundClicked()
{
    QStringList files = QFileDialog::getOpenFileNames(this, "选择音频文件", "", 
        "所有音频文件 (*.mp3 *.wav *.ogg *.flac *.aac *.m4a *.wma *.aiff *.aif *.ape *.wv *.opus *.alac);;" 
        "无损格式 (*.flac *.wav *.aiff *.aif *.ape *.wv *.alac);;" 
        "有损格式 (*.mp3 *.ogg *.aac *.m4a *.wma *.opus);;" 
        "所有文件 (*.*)");
    
    FlowLayout *grid = getCurrentGridLayout();
    if (!grid) return;
    
    for (const QString &file : files) {
        addSoundToGrid(file, nullptr); // Pass nullptr to use current tab
    }
}

void MainWindow::addSoundToGrid(const QString &filePath, SoundBoardWidget *targetBoard)
{
    // Get target board
    SoundBoardWidget *board = targetBoard;
    if (!board) {
        // Use current tab
        QScrollArea *scroll = qobject_cast<QScrollArea*>(m_tabWidget->currentWidget());
        if (scroll) board = qobject_cast<SoundBoardWidget*>(scroll->widget());
    }
    
    if (!board) return; // Should not happen

    QFileInfo fileInfo(filePath);
    // Name is handled inside Sound from filePath

    Sound *sound = new Sound(filePath, this);
    if (!sound->isValid()) {
         delete sound;
         return;
    }
    
    // Connect error signal
    connect(sound, &Sound::errorOccurred, this, [this](const QString &err){
        statusBar()->showMessage("错误: " + err, 5000);
        logMessage("Error: " + err);
    }); 

    // Use Manager
    m_audioManager->addSound(sound);
    logMessage("Added sound: " + sound->getName());

    // Create Button
    SoundButton *btn = new SoundButton(sound, this);
    btn->setSortMode(m_isSortMode); // Apply current sort mode to new button
    
    // Connect toggle request (New Logic)
    connect(btn, &SoundButton::requestPlayToggle, this, &MainWindow::onSoundButtonToggleRequested);
    
    // Connect Remove logic
    connect(btn, &SoundButton::requestRemove, this, &MainWindow::onRemoveSoundSlot);

    // Connect state change for autoswitch
    // Need to use sender() in slot, or capture sound.
    connect(sound, &Sound::playbackStateChanged, this, &MainWindow::onAutoSwitchStateChanged);
    
    // Connect click (just for UI active sound logic, separate from play control)
    connect(btn, &QPushButton::clicked, this, [this, sound]{
        setActiveSound(sound);
    });

    setButtonSize(btn); // Apply current zoom
    m_soundButtons.append(btn);
    
    if (board->layout()) {
        board->layout()->addWidget(btn);
    }
    
    // Smooth Entry Animation
    QGraphicsOpacityEffect *eff = new QGraphicsOpacityEffect(btn);
    eff->setOpacity(0.0);
    btn->setGraphicsEffect(eff);
    btn->show(); 

    QPropertyAnimation *anim = new QPropertyAnimation(eff, "opacity", btn);
    anim->setDuration(500); // Smooth fade in
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve::OutQuad);
    
    // Clean up effect after animation to restore normal rendering pipeline
    connect(anim, &QPropertyAnimation::finished, [btn, eff, anim](){
        btn->setGraphicsEffect(nullptr); 
        // eff will be deleted by setGraphicsEffect(nullptr) logic in some versions? 
        // No, ownership logic is tricky. Safe to delete eff if we own it. 
        // The previous setGraphicsEffect(eff) transferred ownership to btn. 
        // setGraphicsEffect(nullptr) deletes the previous effect.
        anim->deleteLater();
    });
    anim->start(); 
    
    // Add to Playlist
    m_playlistList->addItem(sound->getName());
}

void MainWindow::onStopAllClicked()
{
    m_audioManager->stopAll();
}

void MainWindow::onVolumeChanged(int value)
{
    float vol = value / 100.0f;
    m_audioManager->setGlobalVolume(vol);
}

void MainWindow::changeZoom(int delta)
{
    m_currentZoomLevel += delta;
    if (m_currentZoomLevel < 1) m_currentZoomLevel = 1;
    if (m_currentZoomLevel > 4) m_currentZoomLevel = 4; // Max 4 levels now
    
    updateButtonSizes();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (m_isSortMode) return; // Disable drop in Sort Mode

    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
        
        // --- 【新增】检测深色/浅色模式，设置文字颜色 ---
        QPalette pal = this->palette();
        QColor bgColor = pal.color(QPalette::Window);
        // 计算亮度：如果背景较暗，就是深色模式
        bool isDarkMode = (bgColor.lightness() < 128);
        if (isDarkMode) {
            dragTextOverlay->setStyleSheet("background-color: transparent; font-size: 30px; color: rgba(255, 255, 255, 1.0); font-weight: bold;");
        } else {
            dragTextOverlay->setStyleSheet("background-color: transparent; font-size: 30px; color: rgba(0, 0, 0, 1.0); font-weight: bold;");
        }
        
        // --- 显示两个覆盖层 ---
        dragOverlay->resize(this->size());
        fadeInOverlay(dragOverlay);

        dragTextOverlay->resize(this->size());
        fadeInOverlay(dragTextOverlay); // 文字层在最上面
    }
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_UNUSED(event);
    
    // --- 隐藏两个覆盖层 ---
    fadeOutOverlay(dragOverlay);
    fadeOutOverlay(dragTextOverlay);
}

void MainWindow::dropEvent(QDropEvent *event)
{
    // --- 隐藏两个覆盖层 ---
    fadeOutOverlay(dragOverlay);
    fadeOutOverlay(dragTextOverlay);

    const QMimeData *mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urlList = mimeData->urls();
        if (!urlList.isEmpty()) {
            
            // Check for Project File - load immediately (rare case)
            // Kept simple check here, or move to importer? 
            // Better keep simple single file load here for UX responsiveness
            /*
            for (const QUrl &url : urlList) {
                if (url.toLocalFile().endsWith(".json", Qt::CaseInsensitive)) {
                     loadProject(url.toLocalFile());
                     return; // Don't import other stuff if loading project
                }
            }
            */
            // Ideally logic: if 1 file and json, load. else import.
            if (urlList.size() == 1 && urlList[0].toLocalFile().endsWith(".json", Qt::CaseInsensitive)) {
                 loadProject(urlList[0].toLocalFile());
            } else {
                 m_importer->importFiles(urlList);
            }
            
            event->acceptProposedAction();
        }
    }
}

void MainWindow::onFilesValidated()
{
    // Called when background thread finishes - back on main thread
    QStringList validFiles = m_importWatcher->result();
    
    if (validFiles.isEmpty()) {
        logMessage("No valid media files found.");
        return;
    }
    
    // Check for Conversion Mode
    if (m_isConvertMode) {
        // Ask for Format
        QStringList formats = {"MP3", "WAV", "OGG", "FLAC", "M4A"};
        bool ok;
        QString targetFormat = QInputDialog::getItem(this, "选择转换格式", "目标格式:", formats, 0, false, &ok);
        if (!ok || targetFormat.isEmpty()) return; // Cancelled
        
        targetFormat = targetFormat.toLower();
        
        // Show Overlay
        importOverlay->resize(this->size());
        importTextOverlay->resize(this->size()); // Fix centering
        importTextOverlay->setText("正在转换..."); // Update text
        fadeInOverlay(importOverlay);
        fadeInOverlay(importTextOverlay);
        
        // Setup Watcher
        if (!m_conversionWatcher) {
            m_conversionWatcher = new QFutureWatcher<QStringList>(this);
            connect(m_conversionWatcher, &QFutureWatcher<QStringList>::finished, this, &MainWindow::onConversionFinished);
        }
        
        // Run Batch Conversion in Background
        QFuture<QStringList> future = QtConcurrent::run([validFiles, targetFormat]() -> QStringList {
            QStringList convertedPaths;
            QString appPath = QCoreApplication::applicationDirPath();
            QString exportDirName = "Exported_Audio";
            QDir exportDir(appPath);
            if (!exportDir.exists(exportDirName)) exportDir.mkdir(exportDirName);
            QString exportPath = appPath + "/" + exportDirName;
            
            // Programs
            #ifdef Q_OS_WIN
            QString program = "ffmpeg.exe"; // Try explicit exe on Windows? Or just "ffmpeg"
            #else
            QString program = "ffmpeg";
            #endif
            
            // Check ffmpeg availability? Assuming it's in PATH or app dir
            
            for (const QString &inputPath : validFiles) {
                QFileInfo fi(inputPath);
                
                // If already target format, just skip conversion and add original?
                // User said: "入过格式一样判断一下就不用转换了，直接导入"
                if (fi.suffix().toLower() == targetFormat) {
                    convertedPaths.append(inputPath);
                    continue;
                }
                
                QString outputPath = exportPath + "/" + fi.completeBaseName() + "." + targetFormat;
                
                // Ensure unique name if conflict? Overwrite for now as per logic
                QStringList arguments;
                arguments << "-i" << inputPath << "-y" << outputPath;
                
                QProcess p;
                p.start(program, arguments);
                if (p.waitForFinished(60000)) { // 1 min timeout per file
                    if (p.exitCode() == 0) {
                        convertedPaths.append(outputPath);
                    } else {
                         // Failed
                    }
                }
            }
            return convertedPaths;
        });
        
        m_conversionWatcher->setFuture(future);
        return; // Stop here, wait for conversion
    }
    
    // Normal Flow
    logMessage("Background validation complete. " + QString::number(validFiles.size()) + " valid file(s). Creating UI...");
    
    // Show "Importing..." overlay
    importOverlay->resize(this->size());
    importTextOverlay->resize(this->size()); // Fix centering
    importTextOverlay->setText("导入中...");
    fadeInOverlay(importOverlay);
    fadeInOverlay(importTextOverlay);
    
    // Add to pending queue and process one by one to keep UI smooth
    m_pendingImports.append(validFiles);
    processNextImport();
}

void MainWindow::setButtonSize(SoundButton *btn)
{
    // Sizes: Height 1=60... Width optimized for rectangle (e.g. 1.5x)
    int h = 100;
    switch (m_currentZoomLevel) {
        case 1: h = 80; break; // Old level 2 (Small)
        case 2: h = 100; break; // Old level 3 (Normal) - Default
        case 3: h = 120; break; // Old level 4 (Large)
        case 4: h = 150; break; // Old level 5 (Huge)
    }
    int w = static_cast<int>(h * 1.6); // Rectangular 1.6 aspect ratio
    
    btn->setMinimumSize(w, h);
    btn->setMaximumSize(w, h); 
}

void MainWindow::updateButtonSizes()
{
    for (SoundButton *btn : m_soundButtons) {
        setButtonSize(btn);
    }
}

void MainWindow::setActiveSound(Sound *sound)
{
    if (m_activeSound == sound && sound != nullptr) return; // Already active

    // Deactivate old
    if (m_activeSound) {
        m_activeSound->disconnect(m_progressBar);
        m_activeSound->disconnect(m_playTimeLabel);
        
        // Find corresponding button and de-highlight
        for (SoundButton *btn : m_soundButtons) {
            if (btn->getSound() == m_activeSound) {
                btn->setControlled(false);
                break;
            }
        }
    }

    m_activeSound = sound;
    
    // Refresh Selector
    m_trackingSelector->blockSignals(true);
    m_trackingSelector->clear();
    // Add all playing sounds + active one
    QList<Sound*> playingSounds;
    QList<Sound*> allSounds = m_audioManager->getAllSounds();
    for (Sound *s : allSounds) {
        if (s->isPlaying() || s == m_activeSound) {
            if (!playingSounds.contains(s)) playingSounds.append(s);
        }
    }
    
    int activeIndex = -1;
    for (int i = 0; i < playingSounds.size(); ++i) {
        m_trackingSelector->addItem(playingSounds[i]->getName(), QVariant::fromValue((void*)playingSounds[i]));
        if (playingSounds[i] == m_activeSound) activeIndex = i;
    }
    if (activeIndex >= 0) m_trackingSelector->setCurrentIndex(activeIndex);
    m_trackingSelector->blockSignals(false);


    if (!m_activeSound) {
        m_progressBar->setEnabled(false);
        m_playTimeLabel->setText("00:00 / 00:00");
        return;
    }

    // Highlight New
    for (SoundButton *btn : m_soundButtons) {
        if (btn->getSound() == m_activeSound) {
            btn->setControlled(true);
            break;
        }
    }

    m_progressBar->setEnabled(true);
    m_progressBar->setRange(0, m_activeSound->duration());
    m_progressBar->setValue(m_activeSound->position());

    // Update Slider from Sound
    connect(m_activeSound, &Sound::positionChanged, m_progressBar, [this](qint64 pos){
        if (!m_progressBar->isSliderDown()) {
            m_progressBar->setValue(pos);
        }
        
        // Update Label
        int currentSec = pos / 1000;
        int totalSec = m_activeSound->duration() / 1000;
        QString text = QString("%1:%2 / %3:%4")
            .arg(currentSec / 60, 2, 10, QChar('0'))
            .arg(currentSec % 60, 2, 10, QChar('0'))
            .arg(totalSec / 60, 2, 10, QChar('0'))
            .arg(totalSec % 60, 2, 10, QChar('0'));
        m_playTimeLabel->setText(text);
    });

    // Also update selector list on duration/play changed? 
    // Simplified: Just update when track ends/starts handled by toggle?
    // Actually when a sound stops, it should ideally be removed from list, but fine for now.

    connect(m_activeSound, &Sound::durationChanged, m_progressBar, [this](qint64 dur){
        m_progressBar->setMaximum(dur);
    });
}

void MainWindow::onTrackingSelectionChanged(int index)
{
    if (index < 0) return;
    Sound *sound = (Sound*)m_trackingSelector->itemData(index).value<void*>();
    if (sound) setActiveSound(sound);
}

void MainWindow::onRemoveSoundSlot(SoundButton *btn)
{
    if (!btn) return;
    
    Sound *sound = btn->getSound();
    
    // Clear active sound if it's the one being removed
    if (m_activeSound == sound) {
        setActiveSound(nullptr);
    }
    
    // Cache name BEFORE deletion for playlist search
    QString soundName = sound->getName();
    
    // Remove from UI
    if (btn->parentWidget() && btn->parentWidget()->layout()) {
        btn->parentWidget()->layout()->removeWidget(btn);
    }
    
    m_soundButtons.removeOne(btn);
    
    // Remove from Playlist list
    QList<QListWidgetItem*> items = m_playlistList->findItems(soundName, Qt::MatchExactly);
    for (auto item : items) {
        delete m_playlistList->takeItem(m_playlistList->row(item));
        break; // Remove first match
    }
    
    // Manager handles removal from list and DELETES Sound object immediately
    m_audioManager->removeSound(sound);
    
    // Immediate delete of button to prevent it from accessing deleted sound during later events
    delete btn;
    
    // sound->deleteLater(); // REMOVED: Already deleted by manager!
}

void MainWindow::onToggleArchiveMode(bool checked)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_lastToggleTime < 300) {
        m_btnArchive->blockSignals(true);
        m_btnArchive->setChecked(!checked);
        m_btnArchive->blockSignals(false);
        return;
    }
    m_lastToggleTime = now;
    m_isArchiveMode = checked;
}

void MainWindow::onToggleConcurrentMode(bool checked)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_lastToggleTime < 300) {
        m_btnConcurrent->blockSignals(true);
        m_btnConcurrent->setChecked(!checked);
        m_btnConcurrent->blockSignals(false);
        return;
    }
    m_lastToggleTime = now;
    m_isConcurrentMode = checked;
    // If turning OFF concurrent mode, maybe stop all sounds? Or leave as is.
    // Let's leave as is until next click.
}

void MainWindow::onToggleRestartMode(bool checked)
{
    m_isRestartMode = checked;
}

void MainWindow::onTabChanged(int index)
{
    // Check if "+" tab (last one) is clicked
    if (index == m_tabWidget->count() - 1) {
        QString text = m_tabWidget->tabText(index);
        if (text == "+") {
             // Create new Panel
             int newIndex = m_tabWidget->count() - 1;
             QString newName = QString("面板%1").arg(newIndex + 1); // e.g. Panel 2
             
             // Insert before "+"
             SoundBoardWidget *board = new SoundBoardWidget(this);
             board->setSortMode(m_isSortMode); // Sync sort mode
             
             QScrollArea *scroll = new QScrollArea(this);
             scroll->setWidgetResizable(true);
             scroll->setWidget(board);
             
             // Connect signals? (For drop handling, auto-switch, etc., functionality is inside Board/Button)
             // Board signals: itemReordered, requestAddSound
             connect(board, &SoundBoardWidget::itemReordered, this, [this](){
                 // Maybe nothing needed now? Save logic iterates all.
             });
             connect(board, &SoundBoardWidget::requestAddSound, [this, board](const QString &path){
                 addSoundToGrid(path, board);
             });
             
             m_tabWidget->insertTab(newIndex, scroll, newName);
             m_tabWidget->setCurrentIndex(newIndex);
        }
    }
}

void MainWindow::onTabContextMenu(const QPoint &pos)
{
    int index = m_tabWidget->tabBar()->tabAt(pos);
    if (index == -1) return;
    
    // Don't allow menu on "+" tab
    if (m_tabWidget->tabText(index) == "+") return;
    
    QMenu menu(this);
    QAction *actRename = menu.addAction("重命名");
    QAction *actDelete = menu.addAction("删除面板");
    
    connect(actRename, &QAction::triggered, [this, index](){ renameTab(index); });
    connect(actDelete, &QAction::triggered, [this, index](){ deleteTab(index); });
    
    menu.exec(m_tabWidget->tabBar()->mapToGlobal(pos));
}

void MainWindow::renameTab(int index)
{
    bool ok;
    QString text = QInputDialog::getText(this, "重命名面板", "请输入新名称:", QLineEdit::Normal, m_tabWidget->tabText(index), &ok);
    if (ok && !text.isEmpty()) {
        m_tabWidget->setTabText(index, text);
    }
}

void MainWindow::deleteTab(int index)
{
    // Prevent deleting the currently active tab
    if (index == m_tabWidget->currentIndex()) {
        QMessageBox::warning(this, "无法删除", "无法删除当前正在使用的面板。\n请先切换到其他面板再进行删除。");
        return;
    }

    // Confirm?
    if (QMessageBox::question(this, "删除面板", "确定要删除该面板吗？\n里面的音频将被移除。") != QMessageBox::Yes) {
        return;
    }
    
    QWidget *widget = m_tabWidget->widget(index);
    SoundBoardWidget *board = nullptr;
    QScrollArea *scroll = qobject_cast<QScrollArea*>(widget);
    if (scroll) {
        board = qobject_cast<SoundBoardWidget*>(scroll->widget());
    } else {
        // Fallback if not in scroll area (just in case)
        board = qobject_cast<SoundBoardWidget*>(widget);
    }
    
    // --- Clean up all buttons and sounds in this tab ---
    if (board && board->layout()) {
        FlowLayout *layout = static_cast<FlowLayout*>(board->layout());
        
        // Collect all buttons to remove (can't modify list while iterating)
        QList<SoundButton*> buttonsToRemove;
        for (int i = 0; i < layout->count(); ++i) {
            QLayoutItem *item = layout->itemAt(i);
            if (item && item->widget()) {
                SoundButton *btn = qobject_cast<SoundButton*>(item->widget());
                if (btn) {
                    buttonsToRemove.append(btn);
                }
            }
        }
        
        // First, clear m_activeSound if it's one of the sounds being deleted
        for (SoundButton *btn : buttonsToRemove) {
            Sound *sound = btn->getSound();
            if (m_activeSound == sound) {
                // Disconnect signals first
                if (m_activeSound) {
                    m_activeSound->disconnect(m_progressBar);
                    m_activeSound->disconnect(m_playTimeLabel);
                }
                m_activeSound = nullptr;
                m_progressBar->setEnabled(false);
                m_playTimeLabel->setText("00:00 / 00:00");
            }
        }
        
        // Now remove each button and its sound
        for (SoundButton *btn : buttonsToRemove) {
            Sound *sound = btn->getSound();
            
            // Remove from lists FIRST
            m_soundButtons.removeOne(btn);
            
            // Remove from manager (Deletes sound immediately)
            m_audioManager->removeSound(sound);
            
            // Remove from playlist list
            if (sound) {
                 // Note: sound is already deleted by manager above, so we cannot access it safely 
                 // UNLESS manager's removeSound doesn't delete it?
                 // Let's check AudioManager::removeSound implementation.
                 // It DOES delete sound.
                 // So we must get name BEFORE removal if we need it for playlist.
                 // But wait, the playlist item finding uses 'sound->getName()'. This is broken.
            }
            // Actually, we should find item first.
            
            // Correct Logic:
            // 1. Clean Playlist
            QList<QListWidgetItem*> items = m_playlistList->findItems(btn->text(), Qt::MatchExactly); // Use button text or cache name
            for (auto item : items) {
                 delete m_playlistList->takeItem(m_playlistList->row(item));
            }
            
            // 2. Remove from Manager (Deletes Sound)
            m_audioManager->removeSound(sound);
            
            // 3. Delete Button (Immediate)
             if (btn->parentWidget() && btn->parentWidget()->layout()) {
                btn->parentWidget()->layout()->removeWidget(btn);
            }
            delete btn; 
        }
    }
    
    // Refresh the tracking selector
    m_trackingSelector->blockSignals(true);
    m_trackingSelector->clear();
    m_trackingSelector->blockSignals(false);
    
    m_tabWidget->removeTab(index);
    widget->deleteLater(); // Safe deletion
    
    // Auto-Renumber Panels
    for (int i = 0; i < m_tabWidget->count() - 1; ++i) {
        QString currentName = m_tabWidget->tabText(i);
        if (currentName.startsWith("面板")) {
            QString newName = QString("面板%1").arg(i + 1);
            if (currentName != newName) {
                 m_tabWidget->setTabText(i, newName);
            }
        }
    }
    
    logMessage("Tab deleted and sounds cleaned up.");
}

void MainWindow::addTabWithBoard(const QString &name)
{
     SoundBoardWidget *board = new SoundBoardWidget(this);
     board->setSortMode(m_isSortMode);
     connect(board, &SoundBoardWidget::requestAddSound, [this, board](const QString &path){
         addSoundToGrid(path, board);
     });
     
     QScrollArea *scroll = new QScrollArea(this);
     scroll->setWidgetResizable(true);
     scroll->setWidget(board);
     
     m_tabWidget->addTab(scroll, name);
}

void MainWindow::onToggleSortMode(bool checked)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (now - m_lastToggleTime < 300) {
        m_btnSort->blockSignals(true);
        m_btnSort->setChecked(!checked);
        m_btnSort->blockSignals(false);
        return;
    }
    m_lastToggleTime = now;

    // Toggle UI Locking
    bool enabled = !checked;
    m_btnSave->setEnabled(enabled);
    m_btnArchive->setEnabled(enabled);
    m_btnConcurrent->setEnabled(enabled);
    m_btnRestart->setEnabled(enabled);
    
    setAcceptDrops(enabled); // Disable Window Drops

    // Iterate all SoundBoardWidgets (tabs)
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        QScrollArea *scroll = qobject_cast<QScrollArea*>(m_tabWidget->widget(i));
        if (scroll) {
            SoundBoardWidget *board = qobject_cast<SoundBoardWidget*>(scroll->widget());
            if (board) board->setSortMode(checked);
        }
    }
    
    // Update all buttons Sort State
    for (SoundButton *btn : m_soundButtons) {
        btn->setSortMode(checked);
    }
}

void MainWindow::onAutoSwitchStateChanged(QMediaPlayer::PlaybackState state)
{
    // First, update tracking list in combobox
    // Just force refresh if active sound exists
    if (!m_activeSound) return; 
    
    // Refresh selector is handled inside setActiveSound, we need to re-trigger it or separate logic?
    // Let's just update the list part if we really needed to, but setActiveSound(m_activeSound) does the job of refreshing.
    setActiveSound(m_activeSound); 
    
    // Now Logic: "Highligh stop -> switch next"
    Sound *senderSound = qobject_cast<Sound*>(sender());
    if (!senderSound) return;

    if (state == QMediaPlayer::StoppedState) {
        if (senderSound == m_activeSound) {
            // The CONTROLLED sound stopped. Switch to next playing one.
            Sound *nextCandidate = nullptr;
            QList<Sound*> allSounds = m_audioManager->getAllSounds();
            for (Sound *s : allSounds) {
                if (s != senderSound && s->isPlaying()) {
                    nextCandidate = s;
                    break; // Just pick first found
                }
            }
            if (nextCandidate) {
                setActiveSound(nextCandidate);
            }
        }
        // Else: Non-highlighted sound stopped. maintain current.
    }
}

void MainWindow::onSoundButtonToggleRequested(SoundButton *btn)
{
    if (!btn) return;
    Sound *sound = btn->getSound();
    
    if (sound->isPlaying()) {
        sound->pause();
        return;
    }
    
    // Check concurrent mode
    if (!m_isConcurrentMode) {
        QList<Sound*> allSounds = m_audioManager->getAllSounds();
        for (Sound *s : allSounds) {
            if (s != sound && s->isPlaying()) {
                s->pause(); // Use pause instead of stop to preserve position
            }
        }
    }

    // Restart Mode Check
    if (m_isRestartMode) {
         // Only seek if we have progress to avoid 0-seek glitches on fresh start
         if (sound->position() > 0) {
             sound->setPosition(0);
         }
    }
    
    // Apply current volume from slider before playing
    if (m_volumeSlider) {
        float vol = m_volumeSlider->value() / 100.0f;
        sound->setVolume(vol);
    }
    
    sound->play();
}

void MainWindow::updateAudioLevels()
{
    // Simulate levels for playing sounds
    for (SoundButton *btn : m_soundButtons) {
        Sound *sound = btn->getSound();
        if (sound && sound->isPlaying()) {
             // Simulation: Random between 0.3 and 1.0
             float randomFactor = 0.3f + (static_cast<float>(rand()) / RAND_MAX) * 0.7f;
             btn->setAudioLevel(randomFactor);
        } else {
             btn->setAudioLevel(0.0f);
        }
    }
}

void MainWindow::onSaveProject()
{
    if (m_lastSavePath.isEmpty()) {
        // Prompt for path if not saved before
        QString filter = "Project Files (*.json)";
        QString path = QFileDialog::getSaveFileName(this, "Save Project", QDir::homePath(), filter);
        if (path.isEmpty()) return;
        m_lastSavePath = path;
    }
    saveProject(m_lastSavePath, m_isArchiveMode);
    logMessage("Project saved to: " + m_lastSavePath);
}

void MainWindow::saveProject(const QString &path, bool archive)
{
    // Use shared state generation
    QJsonObject root = getProjectState(archive);
    
    // Determine Save Path
    QString finalSavePath = path;
    
    // Handle Archive Folder Logic (Duplicate logic from helper check needed? 
    // Helper handles file copy, but returning root JSON assumes paths are updated.
    // Wait, getProjectState(true) does the file copying side-effects? 
    // Yes, I implemented it to do so.
    
    // If archiving, we usually want to save the project file inside.
    if (archive && !path.isEmpty()) {
          QString timeStr = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
          QString archiveFolderName = "Archive_" + timeStr;
          // We need access to the dir created in helper? 
          // Re-deriving it:
          QString targetDir = QFileInfo(path).absoluteDir().filePath(archiveFolderName);
          finalSavePath = QDir(targetDir).filePath("Project_" + timeStr + ".json");
    }

    if (m_projectManager->saveProjectToFile(finalSavePath, root)) {
        if (archive) {
            QMessageBox::information(this, "Archived", "Project and files archived.");
        } else {
            statusBar()->showMessage("Project saved to " + finalSavePath, 3000);
        }
    } else {
        QMessageBox::warning(this, "Error", "Could not save project file.");
    }
}

void MainWindow::loadProject(const QString &path)
{
    QJsonObject root = m_projectManager->loadProjectFromFile(path);
    if (root.isEmpty()) {
        QMessageBox::warning(this, "Error", "Could not load or invalid project file.");
        return;
    }
    
    restoreProjectState(root);
    QMessageBox::information(this, "Loaded", "Project loaded successfully.");
}

void MainWindow::logMessage(const QString &msg)
{
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    m_logBuffer.append("[" + timestamp + "] " + msg);
}

void MainWindow::onFadeOutStopClicked()
{
    // Collect all currently playing sounds and their current volumes
    m_fadingSounds.clear();
    m_fadeStartVolumes.clear();
    m_fadingSounds.clear();
    m_fadeStartVolumes.clear();
    QList<Sound*> allSounds = m_audioManager->getAllSounds();
    for (Sound *s : allSounds) {
        if (s->isPlaying()) {
            m_fadingSounds.append(s);
            m_fadeStartVolumes[s] = s->getVolume(); // Capture current volume
        }
    }
    
    if (m_fadingSounds.isEmpty()) return;
    
    logMessage("Fade out started for " + QString::number(m_fadingSounds.size()) + " sound(s).");
    
    // Setup fade parameters
    int durationMs = m_fadeOutDuration->value() * 1000;
    int stepIntervalMs = 30; // Update every 30ms for smoother fade
    m_fadeSteps = durationMs / stepIntervalMs;
    m_fadeCurrentStep = 0;
    
    // Create timer if not exists
    if (!m_fadeTimer) {
        m_fadeTimer = new QTimer(this);
        connect(m_fadeTimer, &QTimer::timeout, this, &MainWindow::onFadeTimerTick);
    }
    
    m_fadeTimer->start(stepIntervalMs);
}

void MainWindow::onFadeTimerTick()
{
    m_fadeCurrentStep++;
    
    float progress = (float)m_fadeCurrentStep / (float)m_fadeSteps;
    if (progress > 1.0f) progress = 1.0f;
    
    // Apply volume to all fading sounds based on their individual starting volumes
    for (Sound *s : m_fadingSounds) {
        float startVol = m_fadeStartVolumes.value(s, 1.0f);
        float volume = startVol * (1.0f - progress);
        if (volume < 0.0f) volume = 0.0f;
        s->setVolume(volume);
    }
    
    // Check if fade complete
    if (m_fadeCurrentStep >= m_fadeSteps) {
        m_fadeTimer->stop();
        
        // Ensure volume is 0, then stop all fading sounds and restore volume
        for (Sound *s : m_fadingSounds) {
            s->setVolume(0.0f); // Ensure zero before stop
            s->stop();
            s->setVolume(1.0f); // Restore to full volume for next play
        }
        
        logMessage("Fade out complete. Sounds stopped.");
        m_fadingSounds.clear();
        m_fadeStartVolumes.clear();
    }
}

void MainWindow::processNextImport()
{
    if (m_pendingImports.isEmpty()) {
        // All files imported - hide overlay
        importOverlay->hide();
        importTextOverlay->hide();
        logMessage("Import complete.");
        return;
    }
    
    // Process one file
    QString file = m_pendingImports.takeFirst();
    addSoundToGrid(file);
    
    // Schedule next file with small delay to keep UI responsive
    if (!m_pendingImports.isEmpty()) {
        QTimer::singleShot(40, this, &MainWindow::processNextImport);
    } else {
        // Last file done - hide overlay
        fadeOutOverlay(importOverlay);
        fadeOutOverlay(importTextOverlay);
        logMessage("Import complete.");
    }
}

// --- Animation Helpers ---

void MainWindow::fadeInOverlay(QWidget *overlay, float targetOpacity)
{
    if (!overlay) return;
    overlay->raise();
    
    QGraphicsOpacityEffect *eff = qobject_cast<QGraphicsOpacityEffect*>(overlay->graphicsEffect());
    if (!eff) {
        eff = new QGraphicsOpacityEffect(overlay);
        overlay->setGraphicsEffect(eff);
    }
    
    QPropertyAnimation *anim = new QPropertyAnimation(eff, "opacity", overlay);
    anim->setDuration(250);
    if (overlay->isHidden()) {
        eff->setOpacity(0.0);
        overlay->show();
    }
    anim->setStartValue(eff->opacity());
    anim->setEndValue(targetOpacity);
    anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(anim, &QPropertyAnimation::finished, anim, &QPropertyAnimation::deleteLater);
    anim->start();
}

void MainWindow::fadeOutOverlay(QWidget *overlay)
{
    if (!overlay || overlay->isHidden()) return;
    
    QGraphicsOpacityEffect *eff = qobject_cast<QGraphicsOpacityEffect*>(overlay->graphicsEffect());
    if (!eff) {
        eff = new QGraphicsOpacityEffect(overlay);
        overlay->setGraphicsEffect(eff);
    }
    
    QPropertyAnimation *anim = new QPropertyAnimation(eff, "opacity", overlay);
    anim->setDuration(200);
    anim->setStartValue(eff->opacity());
    anim->setEndValue(0.0);
    anim->setEasingCurve(QEasingCurve::InCubic);
    
    connect(anim, &QPropertyAnimation::finished, [overlay, anim](){
        overlay->hide();
        anim->deleteLater();
    });
    anim->start();
}

void MainWindow::setThemeMode(int mode)
{
    if (mode == m_themeMode) return; // No change
    
    m_themeMode = mode;
    
    QPalette palette;
    bool isDark = false;
    
    if (m_themeMode == 0) {
        // System - restore original palette
        QApplication::setPalette(m_originalPalette);
        isDark = m_originalPalette.color(QPalette::Window).lightness() < 128;
    } else if (m_themeMode == 1) {
        // Light Mode
        QApplication::setStyle("Fusion");
        palette = QPalette();
        palette.setColor(QPalette::Window, QColor(245, 245, 245));
        palette.setColor(QPalette::WindowText, QColor(30, 30, 30));
        palette.setColor(QPalette::Base, QColor(255, 255, 255));
        palette.setColor(QPalette::AlternateBase, QColor(240, 240, 240));
        palette.setColor(QPalette::Text, QColor(30, 30, 30));
        palette.setColor(QPalette::Button, QColor(255, 255, 255));
        palette.setColor(QPalette::ButtonText, QColor(30, 30, 30));
        palette.setColor(QPalette::Highlight, QColor(0, 122, 255));
        palette.setColor(QPalette::HighlightedText, Qt::white);
        QApplication::setPalette(palette);
        isDark = false;
    } else {
        // Dark Mode
        QApplication::setStyle("Fusion");
        palette = QPalette();
        palette.setColor(QPalette::Window, QColor(28, 28, 30));
        palette.setColor(QPalette::WindowText, Qt::white);
        palette.setColor(QPalette::Base, QColor(44, 44, 46));
        palette.setColor(QPalette::AlternateBase, QColor(58, 58, 60));
        palette.setColor(QPalette::Text, Qt::white);
        palette.setColor(QPalette::Button, QColor(72, 72, 74));
        palette.setColor(QPalette::ButtonText, Qt::white);
        palette.setColor(QPalette::Highlight, QColor(10, 132, 255));
        palette.setColor(QPalette::HighlightedText, Qt::white);
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor(120, 120, 128));
        palette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(120, 120, 128));
        QApplication::setPalette(palette);
        isDark = true;
    }
    
    // Force all SoundButtons to refresh their color state
    for (SoundButton *btn : m_soundButtons) {
        btn->updateAppearance();
    }
    
    // --- Update All Button Styles with unified 12px radius ---
    QString toggleStyle;
    QString normalStyle;
    QString themeActiveStyle = "QPushButton { background-color: #34c759; color: white; border: none; border-radius: 12px; padding: 8px 14px; font-weight: bold; }";
    
    if (isDark) {
        toggleStyle = "QPushButton { background-color: #48484a; color: white; border: none; border-radius: 12px; padding: 8px 14px; }"
                      "QPushButton:checked { background-color: #34c759; font-weight: bold; }"
                      "QPushButton:hover { background-color: #5a5a5c; }";
        normalStyle = "QPushButton { background-color: #48484a; color: white; border: none; border-radius: 12px; padding: 8px 14px; }"
                      "QPushButton:hover { background-color: #5a5a5c; }";
    } else {
        toggleStyle = "QPushButton { background-color: #ffffff; color: #1c1c1e; border: 1px solid #d1d1d6; border-radius: 12px; padding: 8px 14px; }"
                      "QPushButton:checked { background-color: #34c759; color: white; border: none; font-weight: bold; }"
                      "QPushButton:hover { background-color: #f2f2f7; }";
        normalStyle = "QPushButton { background-color: #ffffff; color: #1c1c1e; border: 1px solid #d1d1d6; border-radius: 12px; padding: 8px 14px; }"
                      "QPushButton:hover { background-color: #f2f2f7; }";
    }
    
    // Apply to toggle buttons
    if (m_btnConvertMode) m_btnConvertMode->setStyleSheet(toggleStyle);
    if (m_btnArchive) m_btnArchive->setStyleSheet(toggleStyle);
    if (m_btnConcurrent) m_btnConcurrent->setStyleSheet(toggleStyle);
    if (m_btnRestart) m_btnRestart->setStyleSheet(toggleStyle);
    if (m_btnSort) m_btnSort->setStyleSheet(toggleStyle);
    
    // Apply to normal buttons
    if (m_btnSave) m_btnSave->setStyleSheet(normalStyle);
    if (m_btnFadeOut) m_btnFadeOut->setStyleSheet(normalStyle);
    
    // Update theme button text and style
    if (m_btnTheme) {
        QString themeText;
        if (m_themeMode == 0) themeText = "跟随系统";
        else if (m_themeMode == 1) themeText = "浅色模式";
        else themeText = "深色模式";
        m_btnTheme->setText(themeText);
        m_btnTheme->setStyleSheet(normalStyle);
    }
    
    // --- Update StyledSliders ---
    if (m_progressBar) m_progressBar->setDarkMode(isDark);
    if (m_volumeSlider) m_volumeSlider->setDarkMode(isDark);
    
    logMessage(QString("Theme changed to mode: %1").arg(m_themeMode));
}

void MainWindow::onToggleConvertMode(bool checked)
{
    Q_UNUSED(checked);
    
    // Uncheck immediately (this is a one-shot action, not a toggle)
    if (m_btnConvertMode) {
        m_btnConvertMode->blockSignals(true);
        m_btnConvertMode->setChecked(false);
        m_btnConvertMode->blockSignals(false);
    }
    
    // Open the audio converter dialog
    AudioConverter converter(this);
    
    // If there's a currently selected sound, pre-fill its path
    if (m_activeSound) {
        converter.setInputFile(m_activeSound->getFilePath());
    }
    
    converter.exec();
    
    // If conversion was successful and produced a file, optionally add it
    if (converter.wasSuccessful()) {
        QString outputFile = converter.getOutputFile();
        if (!outputFile.isEmpty()) {
            // Ask if user wants to add the converted file
            if (QMessageBox::question(this, "添加文件", 
                "是否将转换后的文件添加到当前面板?") == QMessageBox::Yes) {
                addSoundToGrid(outputFile);
            }
        }
    }
}

void MainWindow::onConversionFinished()
{
    QStringList result = m_conversionWatcher->result();
    
    // Hide Overlay
    fadeOutOverlay(importOverlay);
    fadeOutOverlay(importTextOverlay);
    
    if (result.isEmpty()) {
        QMessageBox::warning(this, "转换失败", "没有文件被成功转换。");
        return;
    }
    
    logMessage("Conversion complete. " + QString::number(result.size()) + " files ready.");
    
    // Now import the CONVERTED files
    m_pendingImports.append(result);
    processNextImport();
}

void MainWindow::onOpenSettings()
{
    SettingsPage dlg(this);
    
    // Sync UI -> Settings
    dlg.setConcurrentMode(m_isConcurrentMode);
    dlg.setArchiveMode(m_isArchiveMode);
    dlg.setRestartMode(m_isRestartMode);
    dlg.setSortMode(m_isSortMode);
    
    if (m_volumeSlider) dlg.setVolume(m_volumeSlider->value());
    
    // Connect Settings -> UI
    connect(&dlg, &SettingsPage::concurrentModeChanged, this, [this](bool v){
        if (m_btnConcurrent) m_btnConcurrent->setChecked(v);
        // Direct toggle if not clicked? onToggle... checks sender usually or logic.
        // onToggleConcurrentMode handles logic + state.
        // It has a debounce check (300ms). Manual setChecked triggers toggled signal? Yes.
        // Debounce might block it if we spam? 
        // Let's call toggle logic directly if needed or just rely on signal.
        // Warning: Debounce in onToggle might block rapid changes from Slider drag if implemented badly?
        // Switch is toggle, so it's fine.
    });
    
    connect(&dlg, &SettingsPage::archiveModeChanged, this, [this](bool v){
        if (m_btnArchive) m_btnArchive->setChecked(v); 
    });
    
    connect(&dlg, &SettingsPage::restartModeChanged, this, [this](bool v){
        if (m_btnRestart) m_btnRestart->setChecked(v);
    });
    
    connect(&dlg, &SettingsPage::sortModeChanged, this, [this](bool v){
         // Sort mode logic is complex (manual restore fixed it).
         // setChecked triggers onToggleSortMode.
         if (m_btnSort) m_btnSort->setChecked(v);
    });
    
    
    connect(&dlg, &SettingsPage::volumeChanged, this, [this](int v){
        if (m_volumeSlider) m_volumeSlider->setValue(v);
    });
    
    // Fade duration sync
    if (m_fadeOutDuration) dlg.setFadeDuration(m_fadeOutDuration->value());
    connect(&dlg, &SettingsPage::fadeDurationChanged, this, [this](int v){
        if (m_fadeOutDuration) m_fadeOutDuration->setValue(v);
    });
    
    // Log button
    connect(&dlg, &SettingsPage::openLogRequested, this, [this]{
        QString logDir = QCoreApplication::applicationDirPath() + "/logs";
        QDir().mkpath(logDir);
        QDesktopServices::openUrl(QUrl::fromLocalFile(logDir));
    });
    
    // History button
    connect(&dlg, &SettingsPage::showHistoryRequested, this, [this]{
        if (m_playlistDock) m_playlistDock->show();
    });
    
    // Theme mode sync
    dlg.setThemeMode(m_themeMode);
    connect(&dlg, &SettingsPage::themeModeChanged, this, &MainWindow::setThemeMode);
    
    // UI Opacity sync
    dlg.setUiOpacity(m_uiOpacity);
    connect(&dlg, &SettingsPage::uiOpacityChanged, this, [this](int val){
        m_uiOpacity = val;
        if (m_contentWidget) {
            QGraphicsOpacityEffect *effect = qobject_cast<QGraphicsOpacityEffect*>(m_contentWidget->graphicsEffect());
            if (effect) {
                effect->setOpacity(val / 100.0);
            }
        }
    });
    
    dlg.exec();
}

// --- Persistence Implementation ---

void MainWindow::closeEvent(QCloseEvent *event)
{
    autoSave();
    QMainWindow::closeEvent(event);
}

void MainWindow::autoSave()
{
    // Silent Save
    QJsonObject state = getProjectState(false);
    
    QString autoSaveDir = QCoreApplication::applicationDirPath() + "/autosave";
    QDir().mkpath(autoSaveDir);
    
    QString finalPath = autoSaveDir + "/last_session.json";
    QString tempPath = finalPath + ".tmp";
    
    m_projectManager->saveProjectToFile(finalPath, state);
}

void MainWindow::loadAutoSave()
{
    QString autoSavePath = QCoreApplication::applicationDirPath() + "/autosave/last_session.json";
    QJsonObject root = m_projectManager->loadProjectFromFile(autoSavePath);
    
    if (!root.isEmpty()) {
        restoreProjectState(root);
        logMessage("Session restored from auto-save.");
    }
}

QJsonObject MainWindow::getProjectState(bool archive)
{
    QJsonObject root;
    
    // 1. Global Config
    root["concurrentMode"] = m_isConcurrentMode;
    root["archiveMode"] = m_isArchiveMode;
    root["restartMode"] = m_isRestartMode;
    root["sortMode"] = m_isSortMode;
    root["themeMode"] = m_themeMode;
    root["zoomLevel"] = m_currentZoomLevel;
    if (m_volumeSlider) root["masterVolume"] = m_volumeSlider->value();
    if (m_fadeOutDuration) root["fadeOutDuration"] = m_fadeOutDuration->value();
    
    // 2. Sounds & State
    QJsonArray soundsArray;
    
    // Re-sync m_sounds from Layout Order
    QList<Sound*> orderedSounds;
    for (int i = 0; i < m_tabWidget->count(); ++i) {
        QScrollArea *scroll = qobject_cast<QScrollArea*>(m_tabWidget->widget(i));
        if (!scroll) continue;
        SoundBoardWidget *board = qobject_cast<SoundBoardWidget*>(scroll->widget());
        if (!board) continue;
        
        FlowLayout *layout = board->getFlowLayout();
        if (!layout) continue;
        
        for (int j = 0; j < layout->count(); ++j) {
            QLayoutItem *item = layout->itemAt(j);
            if (item && item->widget()) {
                SoundButton *btn = qobject_cast<SoundButton*>(item->widget());
                if (btn) orderedSounds.append(btn->getSound());
            }
        }
    }
    
    QString archiveDir;
    if (archive && !m_lastSavePath.isEmpty()) {
         QString timeStr = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
         QString archiveFolderName = "Archive_" + timeStr;
         archiveDir = QFileInfo(m_lastSavePath).absoluteDir().filePath(archiveFolderName);
         QDir().mkpath(archiveDir);
    }
    
    for (Sound *s : orderedSounds) {
        QJsonObject soundObj;
        soundObj["name"] = s->getName();
        
        QString finalPath = s->getFilePath();
        if (archive && !archiveDir.isEmpty()) {
            QString fileName = QFileInfo(finalPath).fileName();
            QString newPath = QDir(archiveDir).filePath(fileName);
            if (QFile::copy(finalPath, newPath) || QFile::exists(newPath)) {
                finalPath = newPath;
            }
        }
        soundObj["path"] = finalPath;
        
        // --- Extended State ---
        soundObj["volume"] = double(s->getVolume());
        soundObj["position"] = qint64(s->position());
        soundObj["isPlaying"] = s->isPlaying();
        soundObj["audioLevel"] = 1.0; // Dummy
        
        soundsArray.append(soundObj);
    }
    
    if (m_activeSound) {
        root["activeSoundPath"] = m_activeSound->getFilePath();
    }
    
    root["sounds"] = soundsArray;
    root["archived"] = archive; // Just flag
    root["date"] = QDateTime::currentDateTime().toString();
    
    return root;
}

void MainWindow::restoreProjectState(const QJsonObject &root)
{
    // 1. Toggles
    if (root.contains("concurrentMode")) {
        bool val = root["concurrentMode"].toBool();
        if (m_btnConcurrent) m_btnConcurrent->setChecked(val);
        m_isConcurrentMode = val;
    }
    if (root.contains("archiveMode")) {
        bool val = root["archiveMode"].toBool();
        if (m_btnArchive) m_btnArchive->setChecked(val);
        m_isArchiveMode = val;
    }
    if (root.contains("restartMode")) {
        bool val = root["restartMode"].toBool();
        if (m_btnRestart) m_btnRestart->setChecked(val);
        m_isRestartMode = val;
    }
    if (root.contains("sortMode")) {
        bool val = root["sortMode"].toBool();
        
        // 1. Set Button Visual (Block signals to avoid debounce/logic conflicts)
        if (m_btnSort) {
            m_btnSort->blockSignals(true);
            m_btnSort->setChecked(val);
            m_btnSort->blockSignals(false);
        }
        
        // Explicitly update internal state
        if (m_isSortMode != val) {
            m_isSortMode = val;
            // setAcceptDrops(!val); // Handled in loop
        }
        
        // 3. Apply to Global Window State
        setAcceptDrops(!val); // Disable window drops if sort mode is on
        
        // 4. Apply to Existing Boards (e.g. Panel 1)
        for (int i = 0; i < m_tabWidget->count(); ++i) {
             QScrollArea *scroll = qobject_cast<QScrollArea*>(m_tabWidget->widget(i));
             if (scroll) {
                 SoundBoardWidget *board = qobject_cast<SoundBoardWidget*>(scroll->widget());
                 if (board) board->setSortMode(val);
             }
        }
        
        // Note: Buttons are created later in this function, and they will use m_isSortMode
    }
    if (root.contains("themeMode")) {
        int mode = root["themeMode"].toInt();
        setThemeMode(mode);
    }
    if (root.contains("zoomLevel")) {
        int z = root["zoomLevel"].toInt();
        m_currentZoomLevel = z;
        updateButtonSizes();
    }
    if (root.contains("masterVolume")) {
        int vol = root["masterVolume"].toInt();
        if (m_volumeSlider) m_volumeSlider->setValue(vol);
    }
    if (root.contains("fadeOutDuration")) {
        int val = root["fadeOutDuration"].toInt();
        if (m_fadeOutDuration) m_fadeOutDuration->setValue(val);
    }
    
    // 2. Clear Existing
    // 2. Clear Existing
    onStopAllClicked();
    
    // CRITICAL FIX: Disable active sound BEFORE deleting objects
    setActiveSound(nullptr);
    
    // Clear logic (partial duplicate of loadProject, can be unified)
    for (SoundButton *btn : m_soundButtons) {
        if (btn->parentWidget() && btn->parentWidget()->layout()) {
            btn->parentWidget()->layout()->removeWidget(btn);
        }
        delete btn; // IMMEDIATE DELETE to ensure it doesn't access freed Sound later
    }
    m_soundButtons.clear();
    
    // Manager Clear (Deletes Sound objects)
    m_audioManager->clearAll();
    m_playlistList->clear();
    
    // 3. Load Sounds
    QJsonArray soundsArray = root["sounds"].toArray();
    for (const QJsonValue &v : soundsArray) {
        QJsonObject s = v.toObject();
        QString path = s["path"].toString();
        
        if (QFile::exists(path)) {
            // Add (helper needs to return the Sound* or we access last)
            addSoundToGrid(path); 
            
            // Restore State
            Sound *lastSound = nullptr;
            {
               auto all = m_audioManager->getAllSounds();
               if (!all.isEmpty()) lastSound = all.last();
            }
            
            if (lastSound) {
                
                // Volume
                if (s.contains("volume")) lastSound->setVolume(s["volume"].toDouble());
                
                // Position
                if (s.contains("position")) {
                    qint64 pos = s["position"].toVariant().toLongLong();
                    lastSound->setPosition(pos);
                }
                
                // Playing?
                if (s.contains("isPlaying") && s["isPlaying"].toBool()) {
                     // Auto-play restoration? 
                     // User said "prevent sudden crash... restore". 
                     // Maybe don't auto-play on startup to avoid noise blast?
                     // But "restore state" implies playing.
                     // Let's Pause it effectively but keep position?
                     // Or check user intent "automatically save... prevent crash". 
                     // Usually crash recovery implies pause.
                     // But "save buttons state" -> Playing state is a button state.
                     // Let's set it but maybe pause?
                     // I will restore to PAUSED at that position. safer.
                     // lastSound->play(); 
                }
            }
        }
    }
    
    // 4. Restore Active Sound
    if (root.contains("activeSoundPath")) {
        QString activePath = root["activeSoundPath"].toString();
        activePath = QFileInfo(activePath).absoluteFilePath();
        
        QList<Sound*> allSounds = m_audioManager->getAllSounds();
        for (Sound *s : allSounds) {
            if (QFileInfo(s->getFilePath()).absoluteFilePath() == activePath) {
                setActiveSound(s);
                break;
            }
        }
    }
}
