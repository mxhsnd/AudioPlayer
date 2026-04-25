#ifndef PLASMABACKGROUND_H
#define PLASMABACKGROUND_H

#include <QWidget>
#include <QTimer>
#include <QImage>
#include <vector>

class PlasmaBackground : public QWidget
{
    Q_OBJECT

public:
    explicit PlasmaBackground(QWidget *parent = nullptr);
    
    void start();
    void stop();
    void setSpeed(int msInterval); // Default 50ms

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void updatePlasma();

private:
    QTimer *m_timer;
    QImage m_colorBuffer;
    
    // Color grid (HSV values for smooth blending)
    std::vector<std::vector<float>> m_hue;    // 0-360
    std::vector<std::vector<float>> m_sat;    // 0.5-1.0 (vibrant)
    std::vector<std::vector<float>> m_val;    // 0.7-1.0 (bright)
    
    int m_gridWidth = 0;
    int m_gridHeight = 0;
    int m_cellSize = 8; // Each cell is 8x8 pixels for efficiency
    float m_maxDiff = 15.0f; // Max hue difference between neighbors
    float m_changeAmount = 5.0f; // How much to change per update
    bool m_isResizing = false; // Lock during resize
    
    void initGrid();
    void smoothGrid();
    void renderToImage();
    QColor hsvToRgb(float h, float s, float v);
};

#endif // PLASMABACKGROUND_H
