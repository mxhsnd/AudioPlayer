#include "soundbutton.h"
#include <QMenu>
#include <QContextMenuEvent>
#include <QMouseEvent>
#include <QDrag>
#include <QMimeData>
#include <QMimeData>
#include <QMimeData>
#include <QPainter>
#include <QPainterPath>
#include <QFileInfo>
#include <QTime>
#include <QTime>
#include <QApplication>
#include <QCursor>
#include <QLayout>
#include <QVariantAnimation>
#include <QTextOption>
#include <QDesktopServices>
#include <QUrl>


#include "soundbutton.h"
// ... includes ...

// Static Init
SoundButtonStyle* SoundButton::m_style = new SoundButtonStyle();

SoundButton::SoundButton(Sound *sound, QWidget *parent)
    : QPushButton(parent)
    , m_sound(sound)
    , m_isControlled(false)
    , m_sortMode(false)
    , m_isDragging(false)
{
    // setText(m_sound->getName()); // Handled by updateElidedText
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumSize(100, 80); // Grid blocks (More slender)
    setAttribute(Qt::WA_Hover); // Ensure we get hover events
    setAttribute(Qt::WA_TranslucentBackground); // Transparent for rounded corners
    setAutoFillBackground(false); // Don't auto-fill (causes black edges)
    
    // Connect signals
    connect(this, &QPushButton::clicked, this, &SoundButton::onClicked);
    connect(m_sound, &Sound::playbackStateChanged, this, &SoundButton::onPlaybackStateChanged);
    connect(m_sound, &Sound::durationChanged, this, &SoundButton::onDurationChanged);
    
    // Init Info
    QFileInfo fi(m_sound->getFilePath());
    m_extensionText = "." + fi.suffix().toLower();
    m_displayName = QFileInfo(m_sound->getName()).completeBaseName();
    if (m_displayName.isEmpty()) m_displayName = m_sound->getName();
    m_durationText = "00:00"; // Placeholder until loaded

    // Initial style
    // Initial style
    onPlaybackStateChanged(QMediaPlayer::StoppedState);
}

Sound *SoundButton::getSound() const
{
    return m_sound;
}

void SoundButton::setControlled(bool controlled)
{
    if (m_isControlled == controlled) return;
    m_isControlled = controlled;
    // Trigger style update
    onPlaybackStateChanged(m_sound->isPlaying() ? QMediaPlayer::PlayingState : QMediaPlayer::StoppedState);
}

void SoundButton::setSortMode(bool enabled)
{
    m_sortMode = enabled;
    m_isDragging = false; // Reset
    update();
}

void SoundButton::setDragging(bool dragging)
{
    if (m_isDragging == dragging) return;
    m_isDragging = dragging;
    update(); // Trigger repaint to show dashed placeholder
}

void SoundButton::setDragHotSpot(const QPoint &pt)
{
    m_dragHotSpot = pt;
}

QPoint SoundButton::getDragHotSpot() const
{
    return m_dragHotSpot;
}

void SoundButton::setAudioLevel(float targetLevel)
{
    // Smooth Animation Logic
    // Attack (Rise) is fast, Decay (Fall) is slow
    const float attackFactor = 0.4f;
    const float decayFactor = 0.1f;
    
    if (targetLevel > m_audioLevel) {
        // Attack
        m_audioLevel = m_audioLevel * (1.0f - attackFactor) + targetLevel * attackFactor;
    } else {
        // Decay
        m_audioLevel = m_audioLevel * (1.0f - decayFactor) + targetLevel * decayFactor;
    }
    
    // Clamp low values to 0 to prevent ghosting
    if (m_audioLevel < 0.01f) m_audioLevel = 0.0f;
    
    update(); // Redraw
}

void SoundButton::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);
    QAction *openLocationAction = menu.addAction("打开文件所在位置");
    QAction *removeAction = menu.addAction("删除");
    
    QAction *selectedAction = menu.exec(event->globalPos());
    if (selectedAction == removeAction) {
        emit requestRemove(this);
    } else if (selectedAction == openLocationAction) {
        QString path = m_sound->getFilePath();
        QString dir = QFileInfo(path).absolutePath();
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    }
}

void SoundButton::onClicked()
{
    if (m_sortMode) return; // Disable click in sort mode

    // Delegate to parent/controller via signal to handle Concurrent/Solo logic
    emit requestPlayToggle(this);
}

void SoundButton::mousePressEvent(QMouseEvent *event)
{
    if (m_sortMode && event->button() == Qt::LeftButton) {
        // Just accept, don't pass to QPushButton to avoid click effect if dragging
    }
    QPushButton::mousePressEvent(event);
}

void SoundButton::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_sortMode) {
        QPushButton::mouseMoveEvent(event);
        return;
    }

    if (!(event->buttons() & Qt::LeftButton)) return;
    if ((event->pos() - rect().center()).manhattanLength() < 10) return;

    QDrag *drag = new QDrag(this);
    QMimeData *mimeData = new QMimeData;
    
    QByteArray itemData;
    mimeData->setData("application/x-soundbutton", itemData);
    mimeData->setText(m_sound->getName()); 
    drag->setMimeData(mimeData);
    
    // --- Create drag pixmap with proper transparency for rounded corners ---
    // Temporarily remove graphics effect to avoid rendering artifacts
    QGraphicsEffect *oldEffect = graphicsEffect();
    if (oldEffect) {
        setGraphicsEffect(nullptr);
    }
    
    // Create pixmap with alpha channel support for rounded corners
    QPixmap pixmap(size());
    pixmap.fill(Qt::transparent);
    
    // Render using a painter to ensure proper transparency
    QPainter pixmapPainter(&pixmap);
    pixmapPainter.setRenderHint(QPainter::Antialiasing);
    render(&pixmapPainter, QPoint(), QRegion(), QWidget::DrawChildren);
    pixmapPainter.end();
    
    // Overlay ">" arrow at top-left corner -> REMOVED
    /*
    QPainter painter(&pixmap);
    ...
    painter.end();
    */
    
    // Restore effect
    if (oldEffect) {
        setGraphicsEffect(oldEffect);
    }
    
    drag->setPixmap(pixmap);
    
    // HotSpot stays at mouse click position (natural drag behavior)
    drag->setHotSpot(event->pos());
    
    // DragHotSpot for detection: relative offset from mouse to top-left corner
    // Detection point = mouse position - dragHotSpot = button's top-left in parent coords
    setDragHotSpot(event->pos()); // This means: detectionPoint = mousePos - event->pos() + (0,0) = button's top-left
    
    setDragging(true);

    Qt::DropAction dropAction = drag->exec(Qt::MoveAction);
    Q_UNUSED(dropAction);
    
    setDragging(false);
    
    // Force update hover state as drag might swallow leave events
    QPoint localPos = mapFromGlobal(QCursor::pos());
    if (rect().contains(localPos)) {
        if (!m_isHovered) {
            enterEvent(nullptr);
        }
    } else {
        if (m_isHovered) {
            leaveEvent(nullptr);
        }
    }
}



void SoundButton::resizeEvent(QResizeEvent *event)
{
    QPushButton::resizeEvent(event);
    updateElidedText();
}

void SoundButton::updateElidedText()
{
    // Calculate fixed elided text based on button size (unscaled)
    int baseMargin = 6;
    qreal radius = 16.0;
    qreal hPadding = radius * 0.6;
    qreal totalPadding = (baseMargin + hPadding) * 2;
    
    int availableWidth = width() - (int)totalPadding;
    if (availableWidth <= 10) availableWidth = 10;
    
    QFont f = font();
    f.setPointSizeF(10.0); // Match paintEvent size
    // Calculate based on normal weight to keep text stable
    QFontMetrics fm(f);
    m_elidedDisplayName = fm.elidedText(m_displayName, Qt::ElideRight, availableWidth);
    
    // We don't use setText() anymore for display, but useful for accessibility/debug
    setText(m_elidedDisplayName);
}

void SoundButton::onDurationChanged(qint64 duration)
{
    m_durationText = formatDuration(duration);
    update();
}

QString SoundButton::formatDuration(qint64 duration)
{
    if (duration <= 0) return "00:00";
    qint64 seconds = duration / 1000;
    qint64 minutes = seconds / 60;
    seconds %= 60;
    return QString("%1:%2")
            .arg(minutes, 2, 10, QChar('0'))
            .arg(seconds, 2, 10, QChar('0'));
}

// --- Event Handlers ---

void SoundButton::enterEvent(QEnterEvent *event)
{
    Q_UNUSED(event);
    m_isHovered = true;
    animateScale(1.03f); // Slight zoom
    
    // Update colors based on new hover state
    onPlaybackStateChanged(m_sound->isPlaying() ? QMediaPlayer::PlayingState : QMediaPlayer::StoppedState);
}

void SoundButton::leaveEvent(QEvent *event)
{
    Q_UNUSED(event);
    m_isHovered = false;
    animateScale(1.0f); // Restore
    
    // Update colors
    onPlaybackStateChanged(m_sound->isPlaying() ? QMediaPlayer::PlayingState : QMediaPlayer::StoppedState);
}

void SoundButton::onPlaybackStateChanged(QMediaPlayer::PlaybackState state)
{
    // We now handle drawing manually in paintEvent, so we update internal state
    // and animate the background color.
    
    if (m_isDragging) {
        update();
        return;
    }
    
    bool isDark = QApplication::palette().color(QPalette::Window).lightness() < 128;
    QColor targetColor;

    if (state == QMediaPlayer::PlayingState) {
        if (m_isControlled) {
            targetColor = QColor("#43A047"); // Darker Control Green
        } else {
            // Hover effect on playing: slightly brighter
            targetColor = m_isHovered ? QColor("#388E3C") : QColor("#2E7D32"); // Darker Forest Green
        }
    } else {
        // Stopped - need visible contrast with background
        if (isDark) {
            targetColor = m_isHovered ? QColor("#4A4A4A") : QColor("#3A3A3A");
        } else {
            // Light mode: Use visible light gray, NOT pure white
            targetColor = m_isHovered ? QColor("#E8E8E8") : QColor("#DEDEDE");
        }
    }
    
    animateBackgroundColor(targetColor);
    update(); // Schedule redraw for border changes (which are immediate logic in paintEvent)
}

void SoundButton::animateBackgroundColor(const QColor &targetColor)
{
    if (m_bgColor == targetColor) return;
    
    // Stop existing animation to prevent conflicts
    if (m_colorAnim) {
        m_colorAnim->stop();
        m_colorAnim->deleteLater();
        m_colorAnim = nullptr;
    }

    if (!m_bgColor.isValid()) {
        m_bgColor = targetColor;
        update();
        if(!m_bgColor.isValid()) m_bgColor = Qt::transparent; // fallback
        return;
    }

    m_colorAnim = new QVariantAnimation(this);
    m_colorAnim->setDuration(200);
    m_colorAnim->setStartValue(m_bgColor);
    m_colorAnim->setEndValue(targetColor);
    m_colorAnim->setEasingCurve(QEasingCurve::OutQuad);
    
    connect(m_colorAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &val){
        m_bgColor = val.value<QColor>();
        update();
    });
    
    // Clean up pointer when done
    connect(m_colorAnim, &QVariantAnimation::finished, this, [this](){
        if (m_colorAnim && m_colorAnim->state() == QAbstractAnimation::Stopped) {
            m_colorAnim->deleteLater();
            m_colorAnim = nullptr;
        }
    });

    m_colorAnim->start();
}

void SoundButton::animateScale(float targetScale)
{
    // Stop existing scale animation
    if (m_scaleAnim) {
        m_scaleAnim->stop();
        m_scaleAnim->deleteLater();
        m_scaleAnim = nullptr;
    }

    m_scaleAnim = new QVariantAnimation(this);
    m_scaleAnim->setDuration(150); // Fast zoom
    m_scaleAnim->setStartValue(m_scaleFactor);
    m_scaleAnim->setEndValue(targetScale);
    m_scaleAnim->setEasingCurve(QEasingCurve::OutQuad);
    
    connect(m_scaleAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant &val){
        m_scaleFactor = val.toFloat();
        update();
    });
    
     connect(m_scaleAnim, &QVariantAnimation::finished, this, [this](){
        if (m_scaleAnim && m_scaleAnim->state() == QAbstractAnimation::Stopped) {
            m_scaleAnim->deleteLater();
            m_scaleAnim = nullptr;
        }
    });
    
    m_scaleAnim->start();
}

void SoundButton::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    
    QPainter p(this);
    
    // Prepare Style Option
    SoundButtonStyleOption opt;
    opt.text = m_elidedDisplayName;
    opt.durationText = m_durationText;
    opt.extensionText = m_extensionText;
    
    // Index
    if (parentWidget() && parentWidget()->layout()) {
         int idx = parentWidget()->layout()->indexOf(this);
         if (idx >= 0) opt.index = idx;
    }
    
    opt.isPlaying = m_sound->isPlaying();
    opt.isHovered = m_isHovered;
    opt.isPressed = isDown();
    opt.isDragging = m_isDragging;
    opt.isControlled = m_isControlled;
    opt.isDarkMode = QApplication::palette().color(QPalette::Window).lightness() < 128;
    
    opt.audioLevel = m_audioLevel;
    opt.scaleFactor = m_scaleFactor;
    opt.bgColor = m_bgColor;
    
    // Draw using Delegate
    if (m_style) {
        m_style->draw(&p, rect(), opt);
    }
}

void SoundButton::updateAppearance()
{
    // Re-evaluate colors based on current theme and state
    QMediaPlayer::PlaybackState state = m_sound->isPlaying() ? QMediaPlayer::PlayingState : QMediaPlayer::StoppedState;
    onPlaybackStateChanged(state);
}

void SoundButton::checkHoverState()
{
    QPoint localPos = mapFromGlobal(QCursor::pos());
    bool shouldHover = rect().contains(localPos);

    if (m_isHovered != shouldHover) {
        if (shouldHover) {
            enterEvent(nullptr);
        } else {
            leaveEvent(nullptr);
        }
    }
}
