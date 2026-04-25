#ifndef SOUNDBUTTONSTYLE_H
#define SOUNDBUTTONSTYLE_H

#include <QColor>
#include <QString>
#include <QPainter>
#include <QRect>
#include <QApplication>

// Data container for all visual states
struct SoundButtonStyleOption {
    QString text;
    QString durationText;
    QString extensionText;
    int index = -1;
    
    // State flags
    bool isPlaying = false;
    bool isHovered = false;
    bool isPressed = false;
    bool isDragging = false;
    bool isControlled = false;  // Managed by others?
    bool isDarkMode = true;      // Theme hint
    
    // Values
    float audioLevel = 0.0f;
    float scaleFactor = 1.0f;
    QColor bgColor;             // Current animated background color
};

class SoundButtonStyle
{
public:
    SoundButtonStyle();
    virtual ~SoundButtonStyle();

    // The main painting method. Stateless.
    virtual void draw(QPainter *p, const QRect &rect, const SoundButtonStyleOption &opt);

private:
    void drawBackground(QPainter *p, const QPainterPath &path, const QRectF &rect, const SoundButtonStyleOption &opt);
    void drawContent(QPainter *p, const QRectF &rect, const SoundButtonStyleOption &opt);
    void drawAudioLevel(QPainter *p, const QPainterPath &path, const QRectF &rect, const SoundButtonStyleOption &opt);
};

#endif // SOUNDBUTTONSTYLE_H
