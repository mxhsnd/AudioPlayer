#ifndef STYLEDSLIDER_H
#define STYLEDSLIDER_H

#include <QSlider>

class StyledSlider : public QSlider
{
    Q_OBJECT

public:
    explicit StyledSlider(Qt::Orientation orientation, QWidget *parent = nullptr);
    
    void setDarkMode(bool dark);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    bool m_isDark = false;
    int m_grooveHeight = 6;
    
    int valueFromPosition(const QPoint &pos);
};

#endif // STYLEDSLIDER_H
