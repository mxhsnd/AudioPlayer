#ifndef AUDIOLEVELINDICATOR_H
#define AUDIOLEVELINDICATOR_H

#include <QWidget>
#include <QTimer>
#include <QPainter>

class AudioLevelIndicator : public QWidget
{
    Q_OBJECT
public:
    explicit AudioLevelIndicator(QWidget *parent = nullptr) : QWidget(parent) {
        setFixedSize(20, 20);
        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, &AudioLevelIndicator::updateLevel);
        m_timer->start(100); // 10Hz update
    }

    void setPlaying(bool playing) {
        m_isPlaying = playing;
        if (!playing) {
            m_currentLevel = 0.0;
            update();
        }
    }
    
    void setVolume(float volume) { /* todo */ }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        
        QColor color = Qt::green;
        
        if (m_isPlaying) {
             // Simulate fluctuation
             int alpha = 100 + (rand() % 155); 
             color.setAlpha(alpha);
             
             // Glow effect
             p.setBrush(color);
             p.setPen(Qt::NoPen);
             p.drawEllipse(rect());
        } else {
             // Dim
             color = Qt::darkGreen;
             color.setAlpha(50);
             p.setBrush(color);
             p.setPen(Qt::NoPen);
             p.drawEllipse(rect());
        }
    }

private slots:
    void updateLevel() {
        if (m_isPlaying) update();
    }

private:
    QTimer *m_timer;
    bool m_isPlaying = false;
    double m_currentLevel = 0.0;
};

#endif // AUDIOLEVELINDICATOR_H
