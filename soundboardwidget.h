#ifndef SOUNDBOARDWIDGET_H
#define SOUNDBOARDWIDGET_H

#include <QWidget>
#include <QPointer>

class FlowLayout;
class QVariantAnimation;
class SoundButton;
class QLabel;

class SoundBoardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SoundBoardWidget(QWidget *parent = nullptr);
    ~SoundBoardWidget();
    
    void setSortMode(bool enabled);
    bool isSortMode() const { return m_isSortMode; }
    
    FlowLayout* getFlowLayout() const;

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

signals:
    void itemReordered();
    void requestAddSound(const QString &filePath);

private:
    bool m_isSortMode = false;
    
    QPointer<SoundButton> m_draggedBtn = nullptr;
    int m_targetIndex = -1;
    
    // Current indicator (fading in)
    QRectF m_currentRect;
    qreal m_currentOpacity = 0.0;
    QVariantAnimation *m_currentAnim = nullptr;
    
    // Previous indicator (fading out)
    QRectF m_prevRect;
    qreal m_prevOpacity = 0.0;
    QVariantAnimation *m_prevAnim = nullptr;
    
    void setIndicatorTarget(const QRectF &target);
    void hideAllIndicators();
    int calculateIndex(const QPoint &pos);
    QRectF calculateGapRect(int index);
    
    // Complex Reorder Animation
    void startReorderAnimation(int fromIndex, int toIndex, const QPoint &dropPos);
    void startReturnAnimation(const QPoint &dropPos); // Snap back logic
    
    struct ButtonAnimState {
        QPointer<SoundButton> btn;
        QPointer<QLabel> proxy; // High-performance cached visual
        QRect startRect;
        QRect endRect;
    };
    // QList<ButtonAnimState> m_animStates; // Removed, now local
    // QPointer<QLabel> m_ghostWidget = nullptr; // Removed, now local
    // QPointer<QLabel> m_draggedProxy = nullptr; // Removed, now local
    
    int m_activeAnimations = 0;
};

#endif // SOUNDBOARDWIDGET_H
