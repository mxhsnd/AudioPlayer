#ifndef SOUNDBUTTON_H
#define SOUNDBUTTON_H

#include <QPushButton>
#include "sound.h"
#include "soundbuttonstyle.h"

class QVariantAnimation;

class SoundButton : public QPushButton
{
    Q_OBJECT
public:
    explicit SoundButton(Sound *sound, QWidget *parent = nullptr);
    Sound* getSound() const;
    void setControlled(bool controlled); // Highlighting support
    void setSortMode(bool enabled);
    void setDragging(bool dragging); // New visual state
    void setDragHotSpot(const QPoint &pt);
    QPoint getDragHotSpot() const;
    void setAudioLevel(float level); // 0.0 to 1.0
    void updateAppearance(); // Refresh colors after theme change
    void checkHoverState(); // Force update hover state based on cursor position

protected:
    void contextMenuEvent(QContextMenuEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override; // Custom drawing

signals:
    void requestRemove(SoundButton *btn);
    void requestPlayToggle(SoundButton *btn);

private:
    void updateElidedText();
    Sound *m_sound;
    bool m_isControlled; // Track if this is the active one on seekbar
    bool m_sortMode = false;
    bool m_isDragging = false; 
    QPoint m_dragHotSpot;
    
    // Visual Style Delegate
    static SoundButtonStyle *m_style;
    float m_audioLevel = 0.0f;
    
    QString m_durationText;
    QString m_extensionText;
    QString m_displayName; // Name without extension
    QString m_elidedDisplayName; // Fixed elided text
    QString formatDuration(qint64 duration);

private slots:
    void onClicked();
    void onPlaybackStateChanged(QMediaPlayer::PlaybackState state);
    void onDurationChanged(qint64 duration);

private:
    QColor m_bgColor;
    bool m_isHovered = false;
    float m_scaleFactor = 1.0f;
    
    QVariantAnimation *m_colorAnim = nullptr;
    QVariantAnimation *m_scaleAnim = nullptr;
    
    void animateBackgroundColor(const QColor &targetColor);
    void animateScale(float targetScale);
};

#endif // SOUNDBUTTON_H
