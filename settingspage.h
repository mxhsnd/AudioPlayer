#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QDialog>

class ToggleSwitch;
class QSlider;
class QLabel;
class QSpinBox;
class QComboBox;

class SettingsPage : public QDialog
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    
    // Setters to init state
    void setConcurrentMode(bool val);
    void setArchiveMode(bool val);
    void setRestartMode(bool val);
    void setSortMode(bool val);
    void setVolume(int val);
    void setFadeDuration(int val);
    void setThemeMode(int mode);
    void setUiOpacity(int val);

signals:
    void concurrentModeChanged(bool val);
    void archiveModeChanged(bool val);
    void restartModeChanged(bool val);
    void sortModeChanged(bool val);
    void volumeChanged(int val);
    void fadeDurationChanged(int val);
    void themeModeChanged(int mode);
    void uiOpacityChanged(int val);
    void openLogRequested();
    void showHistoryRequested();

private:
    ToggleSwitch *m_tglConcurrent;
    ToggleSwitch *m_tglArchive;
    ToggleSwitch *m_tglRestart;
    ToggleSwitch *m_tglSort;
    
    QSlider *m_volumeSlider;
    QLabel *m_volumeLabel;
    QSpinBox *m_fadeDurationSpinner;
    QComboBox *m_themeCombo;
    QSlider *m_opacitySlider;
    QLabel *m_opacityLabel;
    
    void setupUi();
    QWidget* createToggleRow(const QString &text, ToggleSwitch *sw);
};

#endif // SETTINGSPAGE_H
