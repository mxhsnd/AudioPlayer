#include "styledslider.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>

StyledSlider::StyledSlider(Qt::Orientation orientation, QWidget *parent)
    : QSlider(orientation, parent)
{
    setMinimumHeight(m_grooveHeight + 6);
    setMaximumHeight(m_grooveHeight + 6);
    setCursor(Qt::PointingHandCursor);
}

void StyledSlider::setDarkMode(bool dark)
{
    m_isDark = dark;
    update();
}

int StyledSlider::valueFromPosition(const QPoint &pos)
{
    int margin = 2;
    int sliderLength = width() - margin * 2;
    
    if (sliderLength <= 0) return minimum();
    
    int x = pos.x() - margin;
    x = qBound(0, x, sliderLength);
    
    double ratio = double(x) / double(sliderLength);
    return minimum() + int(ratio * (maximum() - minimum()));
}

void StyledSlider::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        // Jump to clicked position
        int newValue = valueFromPosition(event->pos());
        setValue(newValue);
        emit sliderMoved(newValue);
        event->accept();
    } else {
        QSlider::mousePressEvent(event);
    }
}

void StyledSlider::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        // Drag to position
        int newValue = valueFromPosition(event->pos());
        setValue(newValue);
        emit sliderMoved(newValue);
        event->accept();
    } else {
        QSlider::mouseMoveEvent(event);
    }
}

void StyledSlider::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    
    int h = m_grooveHeight;
    int radius = h / 2;
    int margin = 2;
    
    QRect grooveRect(margin, (height() - h) / 2, width() - margin * 2, h);
    
    // Background (groove)
    QColor bgColor = m_isDark ? QColor(58, 58, 60) : QColor(229, 229, 234);
    QColor borderColor = m_isDark ? QColor(72, 72, 74) : QColor(209, 209, 214);
    
    QPainterPath bgPath;
    bgPath.addRoundedRect(grooveRect, radius, radius);
    
    p.setPen(QPen(borderColor, 0.5));
    p.setBrush(bgColor);
    p.drawPath(bgPath);
    
    // Progress (sub-page) - fully rounded on both ends
    if (maximum() > minimum()) {
        double ratio = double(value() - minimum()) / double(maximum() - minimum());
        int progressWidth = int(grooveRect.width() * ratio);
        
        if (progressWidth > 0) {
            QRect progressRect(grooveRect.left(), grooveRect.top(), 
                               progressWidth, h);
            
            QColor progressColor = m_isDark ? QColor(255, 255, 255) : QColor(0, 122, 255);
            
            // Fully rounded on both ends (same as background)
            QPainterPath progressPath;
            progressPath.addRoundedRect(progressRect, radius, radius);
            
            p.setPen(Qt::NoPen);
            p.setBrush(progressColor);
            p.drawPath(progressPath);
        }
    }
}
