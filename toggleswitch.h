#ifndef TOGGLESWITCH_H
#define TOGGLESWITCH_H

#include <QWidget>
#include <QPropertyAnimation>
#include <QBrush>
#include <QColor>

class ToggleSwitch : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(int offset READ offset WRITE setOffset)
    Q_PROPERTY(QColor brushColor READ brushColor WRITE setBrushColor)

public:
    explicit ToggleSwitch(QWidget *parent = nullptr);
    
    bool isChecked() const { return m_checked; }
    void setChecked(bool checked);

    QSize sizeHint() const override;

    int offset() const { return m_offset; }
    void setOffset(int o);
    
    QColor brushColor() const { return m_brushColor; }
    void setBrushColor(const QColor &c);

signals:
    void toggled(bool checked);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    bool m_checked;
    int m_offset; // Handle position offset
    QColor m_brushColor; // Background color
    
    // Constants
    const int m_height = 28;
    const int m_width = 50;
    const int m_margin = 3;
};

#endif // TOGGLESWITCH_H
