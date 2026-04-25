#include "toggleswitch.h"
#include <QPainter>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>

ToggleSwitch::ToggleSwitch(QWidget *parent)
    : QWidget(parent)
    , m_checked(false)
    , m_offset(0)
    , m_brushColor(QColor(180, 180, 180)) // Default Gray
{
    setFixedSize(m_width, m_height);
    setCursor(Qt::PointingHandCursor);
}

QSize ToggleSwitch::sizeHint() const
{
    return QSize(m_width, m_height);
}

void ToggleSwitch::setOffset(int o)
{
    m_offset = o;
    update();
}

void ToggleSwitch::setBrushColor(const QColor &c)
{
    m_brushColor = c;
    update();
}

void ToggleSwitch::setChecked(bool checked)
{
    if (m_checked == checked) return;
    m_checked = checked;
    
    // Animation
    QPropertyAnimation *posAnim = new QPropertyAnimation(this, "offset");
    posAnim->setDuration(250);
    posAnim->setEasingCurve(QEasingCurve::InOutCubic); // Slightly faster/smooth
    
    QPropertyAnimation *colorAnim = new QPropertyAnimation(this, "brushColor");
    colorAnim->setDuration(250);
    
    int endOffset = m_width - m_height; // End position
    
    if (checked) {
        posAnim->setStartValue(0);
        posAnim->setEndValue(endOffset);
        colorAnim->setStartValue(QColor(180, 180, 180));
        colorAnim->setEndValue(QColor(76, 175, 80)); // Green
    } else {
        posAnim->setStartValue(endOffset);
        posAnim->setEndValue(0);
        colorAnim->setStartValue(QColor(76, 175, 80));
        colorAnim->setEndValue(QColor(180, 180, 180));
    }
    
    QParallelAnimationGroup *group = new QParallelAnimationGroup(this);
    group->addAnimation(posAnim);
    group->addAnimation(colorAnim);
    // group->start(QAbstractAnimation::DeleteWhenStopped); // Qt5/6 diff, safer to connect finished
    connect(group, &QParallelAnimationGroup::finished, group, &QParallelAnimationGroup::deleteLater);
    group->start();
    
    emit toggled(m_checked);
}

void ToggleSwitch::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    
    // Track (Background)
    QRect rect(0, 0, width(), height());
    p.setBrush(m_brushColor);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(rect, height() / 2, height() / 2);
    
    // Handle (Circle)
    // Calc diameter based on margin
    int diameter = height() - 2 * m_margin;
    
    // Safety clamp offset in case animation is preempted or weird
    // Standard Start X: m_margin
    // Standard End X: width() - diameter - m_margin
    
    int x = m_margin + m_offset;
    // Just ensure it's within bounds if manual set
    // Simpler: The offset property drives the X deviation from Left Margin
    
    QRect handleRect(x, m_margin, diameter, diameter);
    p.setBrush(Qt::white);
    
    // Add subtle shadow/border to handle
    // p.setPen(QPen(QColor(220,220,220), 1)); 
    p.drawEllipse(handleRect);
}

void ToggleSwitch::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        setChecked(!m_checked);
    }
    QWidget::mouseReleaseEvent(event);
}

void ToggleSwitch::enterEvent(QEnterEvent *event)
{
    Q_UNUSED(event);
    // Optional: Hover effect (maybe slightly brighten background?)
}

void ToggleSwitch::leaveEvent(QEvent *event)
{
    Q_UNUSED(event);
}
