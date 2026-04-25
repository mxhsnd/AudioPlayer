#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include "sound.h"
#include "soundbutton.h"
#include "audiomanager.h"
#include "projectmanager.h"
#include "fileimporter.h"

class QSpinBox;
template<typename T> class QFutureWatcher;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class QTabWidget;
class FlowLayout;
class QDockWidget;
class QListWidget;
class QLabel;
class QSlider;
class QTabWidget;
class FlowLayout;
class QDockWidget;
class QListWidget;
class QLabel;
class QSlider;
class QComboBox;
class SoundBoardWidget;
class StyledSlider; // Forward Declaration

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override; // Auto-save trigger
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onAddSoundClicked();
    void onStopAllClicked();
    void onVolumeChanged(int value);
    void changeZoom(int delta);
    void onRemoveSoundSlot(SoundButton *btn);
    
    // New Advanced Features
    void onSaveProject();
    void onToggleArchiveMode(bool checked);
    void onToggleConvertMode(bool checked); // New
    void onToggleConcurrentMode(bool checked);
    void onOpenSettings();
    void onToggleRestartMode(bool checked);
    void onToggleSortMode(bool checked); // Added Sort Mode
    void setThemeMode(int mode); // Theme Switcher
    void onFadeOutStopClicked();
    void onFadeTimerTick();
    void onFilesValidated();  // Called when background thread finishes
    void onConversionFinished(); // New background conversion slot

    void onAutoSwitchStateChanged(QMediaPlayer::PlaybackState state); 
    void onSoundButtonToggleRequested(SoundButton *btn);
    void onTrackingSelectionChanged(int index);
    
    void updateAudioLevels(); // Drive VU meter animations
    
    // Tab Management
    void onTabChanged(int index);
    void onTabContextMenu(const QPoint &pos);
    void renameTab(int index);
    void deleteTab(int index);

private:
    Ui::MainWindow *ui;
    
    QLabel *dragOverlay;
    QLabel *dragTextOverlay;
    QLabel *importOverlay;     // "导入中" overlay background
    QLabel *importTextOverlay; // "导入中" text
    QLabel *m_bgLogoLabel = nullptr; // Background logo layer
    QWidget *m_contentWidget = nullptr; // Main content with adjustable opacity
    int m_uiOpacity = 80; // Default 80%
    
    QTabWidget *m_tabWidget;
    QDockWidget *m_playlistDock;
    QListWidget *m_playlistList;
    
    AudioManager *m_audioManager;
    ProjectManager *m_projectManager;
    FileImporter *m_importer;
    QList<SoundButton*> m_soundButtons; 
    
    int m_currentZoomLevel = 2; 
    Sound *m_activeSound = nullptr; 
    StyledSlider *m_progressBar = nullptr; 
    QComboBox *m_trackingSelector = nullptr; 
    StyledSlider *m_volumeSlider = nullptr; // Promoted

    QLabel *m_playTimeLabel = nullptr; 
    
    // Toolbar Buttons
    QPushButton *m_btnSave = nullptr;
    QPushButton *m_btnConvertMode = nullptr;
    QPushButton *m_btnArchive = nullptr;
    QPushButton *m_btnConcurrent = nullptr;
    QPushButton *m_btnRestart = nullptr;
    QPushButton *m_btnSort = nullptr;
    QPushButton *m_btnTheme = nullptr;
    QPushButton *m_btnFadeOut = nullptr;
    QSpinBox *m_fadeOutDuration = nullptr;
    QTimer *m_fadeTimer = nullptr;
    QList<Sound*> m_fadingSounds;
    QMap<Sound*, float> m_fadeStartVolumes;
    int m_fadeSteps = 0;
    int m_fadeCurrentStep = 0;
    
    // Feature Flags
    bool m_isConcurrentMode = false; // Default OFF
    bool m_isArchiveMode = false;
    bool m_isConvertMode = false; // New
    bool m_isRestartMode = true;  // Default ON
    bool m_isSortMode = false; // Added
    int m_themeMode = 0; // 0=System, 1=Light, 2=Dark
    QPalette m_originalPalette; // Store original system palette
    QFutureWatcher<QStringList> *m_conversionWatcher = nullptr; // For async conversion // Added
    QTimer *m_levelTimer = nullptr;
    QString m_lastSavePath;
    qint64 m_lastToggleTime = 0; // Debounce
    QStringList m_logBuffer;
    QStringList m_pendingImports; // Queue for async import
    QFutureWatcher<QStringList> *m_importWatcher = nullptr;
    
    // --- Persistence ---
    QTimer *m_autoSaveTimer = nullptr;
    void autoSave(); 
    void loadAutoSave();
    QJsonObject getProjectState(bool archive); // Helper for refactored save
    void restoreProjectState(const QJsonObject &root); // Helper for refactored load

    // Animation Helpers
    void fadeInOverlay(QWidget *overlay, float targetOpacity = 1.0f);
    void fadeOutOverlay(QWidget *overlay);

    void logMessage(const QString &msg);
    void processNextImport();

    void saveProject(const QString &path, bool archive);
    void loadProject(const QString &path);

    void setupUi();
    void addSoundToGrid(const QString &filePath, SoundBoardWidget *targetBoard = nullptr);
    void addTabWithBoard(const QString &name);
    // QWidget* createGridPage(); // Removed
    FlowLayout* getCurrentGridLayout();
    void setButtonSize(SoundButton *btn);
    void updateButtonSizes();
    void setActiveSound(Sound *sound);
};
#endif // MAINWINDOW_H
