#include "GridWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <algorithm>

GridWidget::GridWidget(Grid* grid, Robot* robot, const Config& config, QWidget* parent)
    : QWidget(parent),
      m_grid(grid),
      m_robot(robot),
      m_config(config),
      m_activeType(CellType::Wall) {
    setMouseTracking(false);
}

QSize GridWidget::sizeHint() const {
    return QSize(m_grid->cols() * m_config.cellPixelSize,
                 m_grid->rows() * m_config.cellPixelSize);
}

QColor GridWidget::colorForCell(const Cell& cell) const {
    switch (cell.type()) {
        case CellType::Empty:           return QColor(235, 235, 235);
        case CellType::Wall:            return QColor(60, 60, 60);
        case CellType::Fire: {
            // Intensity-aware: fireLevel 1 is a light orange ember,
            // fireLevel 5 (maxFireLevel default) is a deep red blaze.
            int level = std::min(5, std::max(1, cell.fireLevel()));
            int red = 200 + level * 10;
            int green = std::max(30, 140 - level * 22);
            return QColor(std::min(255, red), green, 20);
        }
        case CellType::Smoke:           return QColor(150, 150, 150);
        case CellType::Victim:          return QColor(230, 200, 30);
        case CellType::Water:           return QColor(60, 140, 230);
        case CellType::RechargeStation: return QColor(60, 200, 120);
        case CellType::Robot:           return QColor(30, 60, 200);
        case CellType::Goal:            return QColor(160, 60, 200);
        case CellType::Path:            return QColor(200, 220, 255);
        case CellType::SmokeDetector:   return QColor(210, 230, 235);
    }
    return QColor(235, 235, 235);
}

void GridWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    const int size = m_config.cellPixelSize;

    for (int r = 0; r < m_grid->rows(); ++r) {
        for (int c = 0; c < m_grid->cols(); ++c) {
            const Cell& cell = m_grid->at(r, c);
            QRect rect(c * size, r * size, size, size);
            painter.fillRect(rect, colorForCell(cell));

            // Phase 3: smoke is a continuous intensity independent of
            // CellType (see SmokeSystem.h) -- render it as a translucent
            // gray haze so danger is visible in real time without
            // overwriting the cell's actual terrain color.
            if (cell.smoke() > 0.1) {
                int alpha = static_cast<int>(std::min(180.0, cell.smoke() * 18.0));
                painter.fillRect(rect, QColor(90, 90, 90, alpha));
            }

            // Phase 4: smoke detectors alarm visually when triggered,
            // independent of their base color.
            if (cell.type() == CellType::SmokeDetector && cell.alerted()) {
                QPen alertPen(QColor(230, 20, 20));
                alertPen.setWidth(3);
                painter.setPen(alertPen);
                painter.setBrush(Qt::NoBrush);
                painter.drawEllipse(rect.adjusted(4, 4, -4, -4));
            }

            painter.setPen(QColor(210, 210, 210));
            painter.drawRect(rect);
        }
    }

    // Phase 2: overlay the planned path as translucent tiles, and the
    // current target with a distinct outline, both drawn without
    // mutating the underlying Cell types.
    if (!m_overlayPath.empty()) {
        painter.setBrush(QColor(120, 170, 255, 110));
        painter.setPen(Qt::NoPen);
        for (const auto& node : m_overlayPath) {
            QRect rect(node.second * size, node.first * size, size, size);
            painter.fillRect(rect, QColor(120, 170, 255, 110));
        }
    }
    if (m_hasOverlayTarget && m_grid->isValid(m_overlayTarget.first, m_overlayTarget.second)) {
        QRect rect(m_overlayTarget.second * size, m_overlayTarget.first * size, size, size);
        QPen targetPen(QColor(220, 30, 160));
        targetPen.setWidth(3);
        painter.setPen(targetPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(rect.adjusted(2, 2, -2, -2));
    }

    // Draw the robot on top of the grid so it's always visible even if
    // the underlying cell is Fire/Smoke/etc.
    if (m_robot) {
        QRect robotRect(m_robot->col() * size + 3, m_robot->row() * size + 3,
                         size - 6, size - 6);
        painter.setBrush(QColor(20, 40, 180));
        painter.setPen(Qt::black);
        painter.drawEllipse(robotRect);
    }
}

bool GridWidget::pixelToCell(const QPoint& pixel, int& row, int& col) const {
    const int size = m_config.cellPixelSize;
    col = pixel.x() / size;
    row = pixel.y() / size;
    return m_grid->isValid(row, col);
}

void GridWidget::mousePressEvent(QMouseEvent* event) {
    int row = -1, col = -1;
    if (!pixelToCell(event->pos(), row, col)) {
        return;
    }

    if (event->button() == Qt::LeftButton) {
        m_grid->at(row, col).setType(m_activeType);
    } else if (event->button() == Qt::RightButton) {
        // Right click always clears back to Empty -- quick "eraser".
        m_grid->at(row, col).setType(CellType::Empty);
    }

    emit cellClicked(row, col);
    emit statusMessage(QString("Cell (%1, %2) -> %3")
                            .arg(row)
                            .arg(col)
                            .arg(cellTypeToString(m_grid->at(row, col).type())));
    update();
}
