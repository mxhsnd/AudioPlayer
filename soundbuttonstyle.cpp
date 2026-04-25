#include "soundbuttonstyle.h"
#include <QLinearGradient>
#include <QPainterPath>
#include <QTextOption>
#include <QPen>

SoundButtonStyle::SoundButtonStyle()
{
}

SoundButtonStyle::~SoundButtonStyle()
{
}

void SoundButtonStyle::draw(QPainter *p, const QRect &rect, const SoundButtonStyleOption &opt)
{
    p->setRenderHint(QPainter::Antialiasing);

    // 1. Calculate Geometry (Scale Logic)
    int baseMargin = 6;
    QRect baseRect = rect.adjusted(baseMargin, baseMargin, -baseMargin, -baseMargin);
    
    QPointF center = baseRect.center();
    qreal w = baseRect.width() * opt.scaleFactor;
    qreal h = baseRect.height() * opt.scaleFactor;
    
    QRectF drawRect(0, 0, w, h);
    drawRect.moveCenter(center);
    
    // Large Apple-style corners
    qreal radius = 16.0; 
    QPainterPath path;
    path.addRoundedRect(drawRect, radius, radius);

    // --- Draw Drag Placeholder (Sort Mode) ---
    if (opt.isDragging) {
        QPen pen(QColor("#888"));
        pen.setStyle(Qt::DashLine);
        pen.setWidth(2);
        p->setPen(pen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(path); 
        return; 
    }
    
    // --- Draw Layers ---
    drawBackground(p, path, drawRect, opt);
    drawContent(p, drawRect, opt);
    drawAudioLevel(p, path, drawRect, opt);
}

void SoundButtonStyle::drawBackground(QPainter *p, const QPainterPath &path, const QRectF &rect, const SoundButtonStyleOption &opt)
{
    // Base Color from Animation state
    QColor baseColor = opt.bgColor.isValid() ? opt.bgColor : Qt::transparent;
    
    // 1. Structure Gradient
    QLinearGradient bgGradient(rect.topLeft(), rect.bottomRight());
    if (opt.isPlaying) {
        // Active: Vibrant
        bgGradient.setColorAt(0.0, baseColor.lighter(115));
        bgGradient.setColorAt(1.0, baseColor.darker(105));
    } else {
        // Idle: Subtle Glass
        bgGradient.setColorAt(0.0, baseColor.lighter(130));
        bgGradient.setColorAt(1.0, baseColor);
    }
    
    p->setPen(Qt::NoPen);
    p->setBrush(bgGradient);
    p->drawPath(path);
    
    // 2. Top Shine (Glass Reflection)
    QLinearGradient shineGradient(rect.topLeft(), rect.bottomLeft());
    shineGradient.setColorAt(0.0, QColor(255, 255, 255, 40)); 
    shineGradient.setColorAt(0.4, QColor(255, 255, 255, 0));
    p->setBrush(shineGradient);
    p->drawPath(path);

    // 3. Border
    if (!opt.isPlaying) {
        QPen borderPen;
        if (opt.isDarkMode) {
            borderPen.setColor(QColor(80, 80, 82)); // Subtle gray in dark mode
        } else {
            borderPen.setColor(QColor(200, 200, 200)); // Light gray
        }
        borderPen.setWidthF(1.0);
        p->setPen(borderPen);
        p->setBrush(Qt::NoBrush);
        p->drawPath(path);
    }
}

void SoundButtonStyle::drawContent(QPainter *p, const QRectF &rect, const SoundButtonStyleOption &opt)
{
    QColor textColor = opt.isPlaying ? Qt::white : (opt.isDarkMode ? Qt::white : Qt::black);
    
    // Padding
    qreal radius = 16.0;
    qreal hPadding = radius * 0.6;
    qreal vPadding = 6; 
    
    QRectF contentRect = rect.adjusted(hPadding, vPadding, -hPadding, -vPadding);
    
    // 1. Draw Main Text (Name)
    p->setPen(textColor);
    QFont f = p->font(); // Assume font is set by widget
    f.setPointSizeF(10.0); 
    f.setBold(opt.isPlaying || opt.isHovered);
    p->setFont(f);
    
    QRectF textRect = contentRect;
    textRect.setBottom(textRect.bottom() - 12); 
    
    QTextOption option;
    option.setAlignment(Qt::AlignCenter);
    option.setWrapMode(QTextOption::NoWrap);
    p->drawText(textRect, opt.text, option);
    
    // 2. Draw Corner Info
    QFont infoFont = f;
    infoFont.setPointSizeF(7.5);
    infoFont.setBold(false);
    p->setFont(infoFont);
    
    QColor infoColor = textColor;
    infoColor.setAlpha(160); 
    p->setPen(infoColor);
    
    QRectF infoRect = contentRect;
    infoRect.setTop(infoRect.bottom() - 14); 
    
    // Left: Duration
    p->drawText(infoRect, Qt::AlignBottom | Qt::AlignLeft, opt.durationText);
    
    // Right: Extension
    p->drawText(infoRect, Qt::AlignBottom | Qt::AlignRight, opt.extensionText);

    // 3. Draw Index (Top-Left)
    if (opt.index >= 0) {
         QRectF indexRect = contentRect;
         indexRect.setBottom(indexRect.top() + 14);
         p->drawText(indexRect, Qt::AlignTop | Qt::AlignLeft, QString::number(opt.index + 1));
    }
}

void SoundButtonStyle::drawAudioLevel(QPainter *p, const QPainterPath &path, const QRectF &rect, const SoundButtonStyleOption &opt)
{
    if (opt.audioLevel <= 0.01f) return;
    
    qreal barHeight = 4 * opt.scaleFactor;
    
    p->setClipPath(path);
    
    QLinearGradient gradient(rect.left(), 0, rect.right(), 0);
    gradient.setColorAt(0.0, QColor(0, 255, 0, 200));
    gradient.setColorAt(0.5, QColor(255, 255, 0, 200));
    gradient.setColorAt(1.0, QColor(255, 0, 0, 200));
    
    p->setBrush(gradient);
    p->setPen(Qt::NoPen);
    
    QRectF levelRect(rect.left(), rect.bottom() - barHeight, rect.width() * opt.audioLevel, barHeight);
    p->drawRect(levelRect);
    
    p->setClipping(false);
}
