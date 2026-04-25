#include "plasmabackground.h"
#include <QPainter>
#include <QRandomGenerator>
#include <cmath>

PlasmaBackground::PlasmaBackground(QWidget *parent)
    : QWidget(parent)
{
    m_timer = new QTimer(this);
    connect(m_timer, &QTimer::timeout, this, &PlasmaBackground::updatePlasma);
    
    setAttribute(Qt::WA_OpaquePaintEvent);
}

void PlasmaBackground::start()
{
    if (!m_timer->isActive()) {
        m_timer->start(50); // 50ms = 20fps, smooth animation
    }
}

void PlasmaBackground::stop()
{
    m_timer->stop();
}

void PlasmaBackground::setSpeed(int msInterval)
{
    bool wasActive = m_timer->isActive();
    m_timer->stop();
    if (wasActive) {
        m_timer->start(msInterval);
    }
}

void PlasmaBackground::resizeEvent(QResizeEvent *event)
{
    Q_UNUSED(event);
    
    // Lock to prevent concurrent access
    m_isResizing = true;
    
    // Stop timer during grid reinitialization
    bool wasRunning = m_timer->isActive();
    if (wasRunning) {
        m_timer->stop();
    }
    
    initGrid();
    
    // Restart timer if it was running
    if (wasRunning) {
        m_timer->start(50);
    }
    
    m_isResizing = false;
}

void PlasmaBackground::initGrid()
{
    int newWidth = (width() + m_cellSize - 1) / m_cellSize;
    int newHeight = (height() + m_cellSize - 1) / m_cellSize;
    
    if (newWidth <= 0 || newHeight <= 0) return;
    
    // Resize outer vectors (rows)
    m_hue.resize(newHeight);
    m_sat.resize(newHeight);
    m_val.resize(newHeight);
    
    // Resize EACH inner vector (columns) - critical for width increase
    for (int y = 0; y < newHeight; ++y) {
        m_hue[y].resize(newWidth);
        m_sat[y].resize(newWidth);
        m_val[y].resize(newWidth);
    }
    
    // Now update dimensions
    int oldWidth = m_gridWidth;
    int oldHeight = m_gridHeight;
    m_gridWidth = newWidth;
    m_gridHeight = newHeight;
    
    // Initialize NEW cells with random vibrant colors
    QRandomGenerator *gen = QRandomGenerator::global();
    float baseHue = gen->bounded(360);
    
    for (int y = 0; y < m_gridHeight; ++y) {
        int startX = (y < oldHeight) ? oldWidth : 0; // Only init new columns for existing rows
        for (int x = startX; x < m_gridWidth; ++x) {
            m_hue[y][x] = std::fmod(baseHue + (x + y) * 5.0f + gen->bounded(20) - 10, 360.0f);
            if (m_hue[y][x] < 0) m_hue[y][x] += 360.0f;
            m_sat[y][x] = 0.7f + gen->bounded(30) / 100.0f;
            m_val[y][x] = 0.8f + gen->bounded(20) / 100.0f;
        }
    }
    // Init new rows fully
    for (int y = oldHeight; y < m_gridHeight; ++y) {
        for (int x = 0; x < m_gridWidth; ++x) {
            m_hue[y][x] = std::fmod(baseHue + (x + y) * 5.0f + gen->bounded(20) - 10, 360.0f);
            if (m_hue[y][x] < 0) m_hue[y][x] += 360.0f;
            m_sat[y][x] = 0.7f + gen->bounded(30) / 100.0f;
            m_val[y][x] = 0.8f + gen->bounded(20) / 100.0f;
        }
    }
    
    // Smooth initial state
    for (int i = 0; i < 5; ++i) {
        smoothGrid();
    }
    
    renderToImage();
}

void PlasmaBackground::updatePlasma()
{
    // Skip if resizing (grid being reinitialized)
    if (m_isResizing) return;
    
    if (m_gridWidth <= 0 || m_gridHeight <= 0) return;
    if (m_hue.empty() || m_sat.empty() || m_val.empty()) return;
    
    // Safety: verify grid dimensions match
    if ((int)m_hue.size() < m_gridHeight) return;
    if ((int)m_hue[0].size() < m_gridWidth) return;
    
    QRandomGenerator *gen = QRandomGenerator::global();
    
    // Randomly pick a few points to nudge
    int numChanges = std::max(1, (m_gridWidth * m_gridHeight) / 50);
    
    for (int i = 0; i < numChanges; ++i) {
        int x = gen->bounded(m_gridWidth);
        int y = gen->bounded(m_gridHeight);
        
        // Bounds check before accessing
        if (y >= (int)m_hue.size() || x >= (int)m_hue[y].size()) continue;
        
        // Change hue slightly
        float delta = (gen->bounded(200) - 100) / 100.0f * m_changeAmount;
        m_hue[y][x] = std::fmod(m_hue[y][x] + delta + 360.0f, 360.0f);
        
        // Slight saturation/value variation
        m_sat[y][x] = std::clamp(m_sat[y][x] + (gen->bounded(20) - 10) / 1000.0f, 0.6f, 1.0f);
        m_val[y][x] = std::clamp(m_val[y][x] + (gen->bounded(20) - 10) / 1000.0f, 0.7f, 1.0f);
    }
    
    // Smooth the grid to maintain continuity (cream-like diffusion)
    smoothGrid();
    
    renderToImage();
    update();
}

void PlasmaBackground::smoothGrid()
{
    if (m_gridWidth <= 0 || m_gridHeight <= 0) return;
    if (m_hue.empty()) return;
    if ((int)m_hue.size() < m_gridHeight) return;
    if ((int)m_hue[0].size() < m_gridWidth) return;
    
    std::vector<std::vector<float>> newHue = m_hue;
    
    // Average with neighbors while respecting max difference
    for (int y = 0; y < m_gridHeight && y < (int)m_hue.size(); ++y) {
        for (int x = 0; x < m_gridWidth && x < (int)m_hue[y].size(); ++x) {
            float sum = m_hue[y][x];
            int count = 1;
            
            // Check all 8 neighbors
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    int nx = x + dx;
                    int ny = y + dy;
                    if (nx >= 0 && nx < m_gridWidth && ny >= 0 && ny < m_gridHeight &&
                        ny < (int)m_hue.size() && nx < (int)m_hue[ny].size()) {
                        // Handle hue wrap-around (0/360 boundary)
                        float diff = m_hue[ny][nx] - m_hue[y][x];
                        if (diff > 180) diff -= 360;
                        if (diff < -180) diff += 360;
                        
                        // Clamp difference to max allowed
                        diff = std::clamp(diff, -m_maxDiff, m_maxDiff);
                        sum += m_hue[y][x] + diff;
                        count++;
                    }
                }
            }
            
            if (y < (int)newHue.size() && x < (int)newHue[y].size()) {
                newHue[y][x] = std::fmod(sum / count + 360.0f, 360.0f);
            }
        }
    }
    
    m_hue = newHue;
}

void PlasmaBackground::renderToImage()
{
    if (width() <= 0 || height() <= 0) return;
    if (m_gridWidth <= 0 || m_gridHeight <= 0) return;
    if (m_hue.empty() || m_sat.empty() || m_val.empty()) return;
    
    m_colorBuffer = QImage(width(), height(), QImage::Format_RGB32);
    
    for (int py = 0; py < height(); ++py) {
        int gy = py / m_cellSize;
        if (gy >= m_gridHeight) gy = m_gridHeight - 1;
        if (gy < 0) gy = 0;
        
        QRgb *scanline = reinterpret_cast<QRgb*>(m_colorBuffer.scanLine(py));
        
        for (int px = 0; px < width(); ++px) {
            int gx = px / m_cellSize;
            if (gx >= m_gridWidth) gx = m_gridWidth - 1;
            if (gx < 0) gx = 0;
            
            // Bounds safety check
            if (gy >= (int)m_hue.size() || gx >= (int)m_hue[gy].size()) {
                scanline[px] = qRgb(28, 28, 30); // Fallback dark color
                continue;
            }
            
            // Bilinear interpolation for smooth color transitions
            float fx = (px % m_cellSize) / float(m_cellSize);
            float fy = (py % m_cellSize) / float(m_cellSize);
            
            int gx1 = std::min(gx + 1, m_gridWidth - 1);
            int gy1 = std::min(gy + 1, m_gridHeight - 1);
            
            // Extra bounds check for safety
            if (gy1 >= (int)m_hue.size() || gx1 >= (int)m_hue[gy].size() ||
                gx1 >= (int)m_hue[gy1].size()) {
                scanline[px] = qRgb(28, 28, 30);
                continue;
            }
            
            // Interpolate hue (handle wrap-around carefully)
            float h00 = m_hue[gy][gx];
            float h10 = m_hue[gy][gx1];
            float h01 = m_hue[gy1][gx];
            float h11 = m_hue[gy1][gx1];
            
            // Simple linear interpolation (ignoring wrap for simplicity)
            float h = h00 * (1-fx) * (1-fy) + h10 * fx * (1-fy) + 
                      h01 * (1-fx) * fy + h11 * fx * fy;
            float s = m_sat[gy][gx] * (1-fx) * (1-fy) + m_sat[gy][gx1] * fx * (1-fy) +
                      m_sat[gy1][gx] * (1-fx) * fy + m_sat[gy1][gx1] * fx * fy;
            float v = m_val[gy][gx] * (1-fx) * (1-fy) + m_val[gy][gx1] * fx * (1-fy) +
                      m_val[gy1][gx] * (1-fx) * fy + m_val[gy1][gx1] * fx * fy;
            
            QColor c = hsvToRgb(std::fmod(h + 360.0f, 360.0f), s, v);
            scanline[px] = c.rgb();
        }
    }
}

QColor PlasmaBackground::hsvToRgb(float h, float s, float v)
{
    return QColor::fromHsvF(h / 360.0f, s, v);
}

void PlasmaBackground::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    
    if (m_colorBuffer.isNull()) {
        initGrid();
    }
    
    QPainter painter(this);
    painter.drawImage(0, 0, m_colorBuffer);
}
