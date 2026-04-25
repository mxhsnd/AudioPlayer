#include "soundboardwidget.h"
#include "flowlayout.h"
#include "soundbutton.h"
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QMimeData>
#include <QPainter>
#include <QVariantAnimation>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>

SoundBoardWidget::SoundBoardWidget(QWidget *parent)
    : QWidget(parent)
{
    setAcceptDrops(true);
    new FlowLayout(this);
}

SoundBoardWidget::~SoundBoardWidget()
{
}

FlowLayout* SoundBoardWidget::getFlowLayout() const
{
    return static_cast<FlowLayout*>(layout());
}

void SoundBoardWidget::setSortMode(bool enabled)
{
    m_isSortMode = enabled;
    if (!enabled) {
        hideAllIndicators();
    }
    update();
}

void SoundBoardWidget::dragEnterEvent(QDragEnterEvent *event)
{
    m_targetIndex = -1;
    m_draggedBtn = nullptr;

    if (m_isSortMode) {
        if (event->mimeData()->hasFormat("application/x-soundbutton")) {
            SoundButton *btn = qobject_cast<SoundButton*>(event->source());
            if (btn) {
                m_draggedBtn = btn;
                event->acceptProposedAction();
                return;
            }
        }
    }
    event->ignore();
}

void SoundBoardWidget::dragMoveEvent(QDragMoveEvent *event)
{
    if (m_isSortMode && m_draggedBtn) {
        QPoint effectivePos = event->position().toPoint() - m_draggedBtn->getDragHotSpot();
        m_targetIndex = calculateIndex(effectivePos);
        
        if (m_targetIndex != -1) {
            QRectF targetRect = calculateGapRect(m_targetIndex);
            setIndicatorTarget(targetRect);
            event->acceptProposedAction();
        } else {
            setIndicatorTarget(QRectF());
             event->acceptProposedAction();
        }
    } else {
        event->ignore();
    }
}

void SoundBoardWidget::dragLeaveEvent(QDragLeaveEvent *event)
{
    Q_UNUSED(event);
    m_targetIndex = -1;
    hideAllIndicators();
}

void SoundBoardWidget::setIndicatorTarget(const QRectF &target)
{
    if (target == m_currentRect) return;
    
    if (m_currentOpacity > 0.1 && !m_currentRect.isEmpty()) {
        m_prevRect = m_currentRect;
        m_prevOpacity = m_currentOpacity;
        
        if (m_prevAnim) { m_prevAnim->stop(); m_prevAnim->deleteLater(); }
        m_prevAnim = new QVariantAnimation(this);
        m_prevAnim->setDuration(100); 
        m_prevAnim->setStartValue(m_prevOpacity);
        m_prevAnim->setEndValue(0.0);
        connect(m_prevAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v){
            m_prevOpacity = v.toReal();
            update();
        });
        connect(m_prevAnim, &QVariantAnimation::finished, this, [this](){
            m_prevRect = QRectF();
            m_prevOpacity = 0.0;
        });
        m_prevAnim->start();
    }
    
    m_currentRect = target;
    if (target.isEmpty()) {
         m_currentOpacity = 0.0;
         if (m_currentAnim) { m_currentAnim->stop(); m_currentAnim->deleteLater(); m_currentAnim = nullptr; }
         update();
         return;
    }
    
    if (m_currentAnim) { m_currentAnim->stop(); m_currentAnim->deleteLater(); }
    m_currentAnim = new QVariantAnimation(this);
    m_currentAnim->setDuration(200); 
    m_currentAnim->setStartValue(m_currentOpacity);
    m_currentAnim->setEndValue(1.0);
    connect(m_currentAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v){
        m_currentOpacity = v.toReal();
        update();
    });
    m_currentAnim->start();
}

void SoundBoardWidget::hideAllIndicators()
{
    setIndicatorTarget(QRectF());
}

QRectF SoundBoardWidget::calculateGapRect(int index)
{
    FlowLayout *layout = getFlowLayout();
    QList<QLayoutItem*> staticItems;
    for (int i=0; i<layout->count(); ++i) {
        QLayoutItem *item = layout->itemAt(i);
        if (item->widget() != m_draggedBtn) staticItems.append(item);
    }
    
    if (index < staticItems.size()) {
        QRect geo = staticItems[index]->geometry();
        return QRectF(geo.left() - 2, geo.top(), 4, geo.height());
    } else if (!staticItems.isEmpty()) {
        QRect geo = staticItems.last()->geometry();
        return QRectF(geo.right() + 2, geo.top(), 4, geo.height());
    }
    return QRectF();
}

int SoundBoardWidget::calculateIndex(const QPoint &pos)
{
    FlowLayout *layout = getFlowLayout();
    QList<QLayoutItem*> staticItems;
    for (int i=0; i<layout->count(); ++i) {
        QLayoutItem *item = layout->itemAt(i);
        if (item->widget() != m_draggedBtn) {
            staticItems.append(item);
        }
    }
    
    for (int k = 0; k <= staticItems.size(); ++k) {
        QLayoutItem *leftItem = (k > 0) ? staticItems[k-1] : nullptr;
        QLayoutItem *rightItem = (k < staticItems.size()) ? staticItems[k] : nullptr;
        
        QList<QRect> zones;
        if (leftItem) {
            QRect geo = leftItem->geometry();
            int w = geo.width();
            int zoneLeft = geo.right() - (w / 3);
            int zoneRight = geo.right() + (w / 3); 
            zones.append(QRect(zoneLeft, geo.top(), zoneRight - zoneLeft, geo.height()));
        }
        if (rightItem) {
            QRect geo = rightItem->geometry();
            int w = geo.width();
            int zoneLeft = geo.left() - (w / 3); 
            int zoneRight = geo.left() + (w / 3);
            zones.append(QRect(zoneLeft, geo.top(), zoneRight - zoneLeft, geo.height()));
        }
        if (k == 0 && rightItem) {
             QRect geo = rightItem->geometry();
             zones.append(QRect(geo.left() - 20, geo.top(), 20 + geo.width()/3, geo.height()));
        }
        
        for (const QRect &z : zones) {
            if (z.contains(pos)) return k; 
        }
    }
    
    return -1;
}

void SoundBoardWidget::dropEvent(QDropEvent *event)
{
    if (m_isSortMode && m_draggedBtn) {
        QPoint visualStartPos = event->position().toPoint() - m_draggedBtn->getDragHotSpot();
        
        // If animation is running (overlap), force Snap Back
        if (m_activeAnimations > 0) {
             startReturnAnimation(visualStartPos);
        }
        else if (m_targetIndex != -1) {
            startReorderAnimation(getFlowLayout()->indexOf(m_draggedBtn), m_targetIndex, visualStartPos);
            emit itemReordered();
        } else {
            startReturnAnimation(visualStartPos);
        }
        
        m_targetIndex = -1;
        hideAllIndicators();
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

// Snap back animation when no valid drop target found
void SoundBoardWidget::startReturnAnimation(const QPoint &dropPos)
{
    m_activeAnimations++;
    QRect startRect = m_draggedBtn->geometry(); 
    
    // Locals
    QPointer<QLabel> ghostWidget = new QLabel(this);
    ghostWidget->setGeometry(startRect);
    m_draggedBtn->setDragging(true); 
    ghostWidget->setPixmap(m_draggedBtn->grab());
    ghostWidget->setScaledContents(true);
    ghostWidget->show();
    ghostWidget->setStyleSheet("background: transparent");
    QGraphicsOpacityEffect *ghostOp = new QGraphicsOpacityEffect(ghostWidget.data());
    ghostOp->setOpacity(1.0);
    ghostWidget->setGraphicsEffect(ghostOp);
    
    QPointer<QLabel> draggedProxy = new QLabel(this);
    draggedProxy->setGeometry(QRect(dropPos, startRect.size())); 
    m_draggedBtn->setDragging(false); 
    draggedProxy->setPixmap(m_draggedBtn->grab());
    draggedProxy->setScaledContents(true);
    draggedProxy->show();
    draggedProxy->setStyleSheet("background: transparent");
    draggedProxy->raise();

    // Hide Real Button
    QGraphicsOpacityEffect *realOp = new QGraphicsOpacityEffect(m_draggedBtn.data());
    realOp->setOpacity(0.0);
    m_draggedBtn->setGraphicsEffect(realOp);
    
    // Animation
    QVariantAnimation *anim = new QVariantAnimation(this);
    anim->setDuration(250); 
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve::InOutQuad);
    
    QRect proxyStartGeo = QRect(dropPos, startRect.size());
    QRect proxyEndGeo = startRect;
    
    connect(anim, &QVariantAnimation::valueChanged, this, [this, ghostWidget, draggedProxy, proxyStartGeo, proxyEndGeo](const QVariant &val){
        qreal progress = val.toReal();
        
        if (ghostWidget) {
             if (auto *op = qobject_cast<QGraphicsOpacityEffect*>(ghostWidget->graphicsEffect())) 
                op->setOpacity(1.0 - progress);
        }
        
        if (draggedProxy) {
            int x = proxyStartGeo.x() + (proxyEndGeo.x() - proxyStartGeo.x()) * progress;
            int y = proxyStartGeo.y() + (proxyEndGeo.y() - proxyStartGeo.y()) * progress;
            draggedProxy->move(x, y);
        }
    });

    QPointer<SoundButton> safeDragBtn = m_draggedBtn;
    connect(anim, &QVariantAnimation::finished, this, [this, anim, safeDragBtn, ghostWidget, draggedProxy](){
        m_activeAnimations--;
        
        if (ghostWidget) ghostWidget->deleteLater(); 
        if (draggedProxy) draggedProxy->deleteLater(); 
        
        if (safeDragBtn) {
            safeDragBtn->setHidden(false); 
            safeDragBtn->setGraphicsEffect(nullptr);
        }
        anim->deleteLater();
        
        FlowLayout *layout = getFlowLayout();
        for (int i = 0; i < layout->count(); ++i) {
             if (QLayoutItem *item = layout->itemAt(i)) {
                 if (SoundButton *btn = qobject_cast<SoundButton*>(item->widget())) {
                     btn->checkHoverState();
                 }
             }
        } 
    });
    
    anim->start();
}

void SoundBoardWidget::startReorderAnimation(int fromIndex, int toIndex, const QPoint &dropPos)
{
    m_activeAnimations++;
    FlowLayout *layout = getFlowLayout();
    QList<SoundButton*> allButtons;
    for (int i = 0; i < layout->count(); ++i) {
        if (QLayoutItem *item = layout->itemAt(i)) {
             if (SoundButton *btn = qobject_cast<SoundButton*>(item->widget())) {
                 allButtons.append(btn);
             }
        }
    }

    // Capture Start Rects
    QMap<SoundButton*, QRect> startRects;
    for (SoundButton *btn : allButtons) {
        startRects[btn] = btn->geometry();
    }
    QRect draggedOldRect = startRects[m_draggedBtn];
    QPixmap startPixmap = m_draggedBtn->grab(); // Snapshot with OLD Index

    // Update Layout
    layout->removeWidget(m_draggedBtn);
    int safeIndex = qBound(0, toIndex, layout->count());
    layout->insertWidget(safeIndex, m_draggedBtn);
    
    setUpdatesEnabled(false);
    layout->setGeometry(this->rect()); 
    QMap<SoundButton*, QRect> endRects;
    for (SoundButton *btn : allButtons) {
        endRects[btn] = btn->geometry();
    }
    setUpdatesEnabled(true);
    
    // Create Proxies
    QList<ButtonAnimState> animStates;
    
    // Ghost
    QPointer<QLabel> ghostWidget = new QLabel(this);
    ghostWidget->setGeometry(draggedOldRect);
    m_draggedBtn->setDragging(true); 
    ghostWidget->setPixmap(startPixmap); // Use OLD Index snapshot
    ghostWidget->setScaledContents(true);
    ghostWidget->show();
    ghostWidget->setStyleSheet("background: transparent");
    QGraphicsOpacityEffect *ghostOp = new QGraphicsOpacityEffect(ghostWidget.data());
    ghostOp->setOpacity(1.0);
    ghostWidget->setGraphicsEffect(ghostOp);
    
    // Dragged Proxy
    QPointer<QLabel> draggedProxy = new QLabel(this);
    draggedProxy->setGeometry(QRect(dropPos, draggedOldRect.size())); 
    m_draggedBtn->setDragging(false); 
    draggedProxy->setPixmap(m_draggedBtn->grab());
    draggedProxy->setScaledContents(true);
    draggedProxy->show();
    draggedProxy->setStyleSheet("background: transparent");

    // Hide Real Dragged Button
    QGraphicsOpacityEffect *realOp = new QGraphicsOpacityEffect(m_draggedBtn.data());
    realOp->setOpacity(0.0);
    m_draggedBtn->setGraphicsEffect(realOp);
    m_draggedBtn->setGeometry(endRects[m_draggedBtn]);

    // Other Buttons
    for (SoundButton *btn : allButtons) {
        if (btn == m_draggedBtn) continue;
        
        if (startRects[btn] != endRects[btn]) {
            ButtonAnimState state;
            state.btn = btn;
            state.startRect = startRects[btn];
            state.endRect = endRects[btn];
            
            QLabel *proxy = new QLabel(this);
            proxy->setGeometry(state.startRect);
            proxy->setPixmap(btn->grab());
            proxy->setScaledContents(true);
            proxy->show();
            proxy->setStyleSheet("background: transparent");
            state.proxy = proxy;
            
            animStates.append(state);
            
            // Hide real button
            QGraphicsOpacityEffect *op = new QGraphicsOpacityEffect(btn);
            op->setOpacity(0.0);
            btn->setGraphicsEffect(op);
        }
    }
    
    // Ensure dragged proxy is on top
    if (draggedProxy) draggedProxy->raise();
    
    // Animation Director
    QVariantAnimation *anim = new QVariantAnimation(this);
    anim->setDuration(250); 
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setEasingCurve(QEasingCurve::InOutQuad);
    
    QRect draggedStartGeo = QRect(dropPos, draggedOldRect.size());
    QRect draggedEndGeo = endRects[m_draggedBtn];
    
    connect(anim, &QVariantAnimation::valueChanged, this, [this, draggedStartGeo, draggedEndGeo, ghostWidget, draggedProxy, animStates](const QVariant &val){
        qreal progress = val.toReal();
        
        // Ghost Fade
        if (ghostWidget) {
            if (QGraphicsOpacityEffect *op = qobject_cast<QGraphicsOpacityEffect*>(ghostWidget->graphicsEffect())) {
                op->setOpacity(1.0 - progress);
            }
        }
        
        // Dragged Proxy Move
        if (draggedProxy) {
            int x = draggedStartGeo.x() + (draggedEndGeo.x() - draggedStartGeo.x()) * progress;
            int y = draggedStartGeo.y() + (draggedEndGeo.y() - draggedStartGeo.y()) * progress;
            draggedProxy->move(x, y);
        }
        
        // Others Move
        for (const ButtonAnimState &state : animStates) {
            if (state.proxy) {
                int x = state.startRect.x() + (state.endRect.x() - state.startRect.x()) * progress;
                int y = state.startRect.y() + (state.endRect.y() - state.startRect.y()) * progress;
                state.proxy->move(x, y);
            }
        }
    });
    
    QPointer<SoundButton> safeDragBtn = m_draggedBtn;
    connect(anim, &QVariantAnimation::finished, this, [this, anim, safeDragBtn, ghostWidget, draggedProxy, animStates](){
        m_activeAnimations--;

        if (ghostWidget) { ghostWidget->deleteLater(); }
        if (draggedProxy) { draggedProxy->deleteLater(); }
        
        for (const ButtonAnimState &state : animStates) {
            if (state.proxy) state.proxy->deleteLater();
            if (state.btn) {
                state.btn->setGraphicsEffect(nullptr); 
                state.btn->setGeometry(state.endRect); 
            }
        }
        
        // Restore Dragged Button
        if (safeDragBtn) {
            safeDragBtn->setHidden(false); 
            safeDragBtn->setGraphicsEffect(nullptr); // Just show it immediately as it landed
        }
        
        anim->deleteLater();
        getFlowLayout()->invalidate(); 
        
        // Check hover state for all buttons to correct fake previews
        FlowLayout *layout = getFlowLayout();
        for (int i = 0; i < layout->count(); ++i) {
             if (QLayoutItem *item = layout->itemAt(i)) {
                 if (SoundButton *btn = qobject_cast<SoundButton*>(item->widget())) {
                     btn->checkHoverState();
                 }
             }
        } 
    });
    
    anim->start();
}


void SoundBoardWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    
    if (!m_isSortMode || !m_draggedBtn) return;
    
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    QColor baseColor = palette().text().color();
    
    // Draw previous indicator (fading out)
    if (m_prevOpacity > 0.01 && !m_prevRect.isEmpty()) {
        QColor lineColor = baseColor;
        lineColor.setAlphaF(m_prevOpacity);
        painter.setPen(QPen(lineColor, 4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(m_prevRect.center().x(), m_prevRect.top(), 
                         m_prevRect.center().x(), m_prevRect.bottom());
    }
    
    // Draw current indicator (fading in)
    if (m_currentOpacity > 0.01 && !m_currentRect.isEmpty()) {
        QColor lineColor = baseColor;
        lineColor.setAlphaF(m_currentOpacity);
        painter.setPen(QPen(lineColor, 4, Qt::SolidLine, Qt::RoundCap));
        painter.drawLine(m_currentRect.center().x(), m_currentRect.top(), 
                         m_currentRect.center().x(), m_currentRect.bottom());
    }
}
