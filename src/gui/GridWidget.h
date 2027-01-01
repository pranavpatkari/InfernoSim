#pragma once

#include <QWidget>
#include "../core/Grid.h"
#include "../core/Config.h"
#include "../simulation/Robot.h"

/**
 * @file GridWidget.h
 * @brief Renders the Grid + Robot using QPainter and translates mouse
 * clicks into cell edits.
 *
 * Single responsibility: visualization + input capture for the grid.
 * It does not run simulation logic itself -- MainWindow owns the tick
 * loop and calls update() on this widget after each tick.
 */
class GridWidget : public QWidget {
    Q_OBJECT

public:
    explicit GridWidget(Grid* grid, Robot* robot, const Config& config, QWidget* parent = nullptr);

    /// Sets which CellType left-click will paint.
    void setActiveCellType(CellType type) { m_activeType = type; }

    /// Phase 2: overlay showing the Simulation's current planned path
    /// and target, without mutating actual Cell types (see readPhase2.md).
    void setOverlayPath(const std::vector<std::pair<int, int>>& path) { m_overlayPath = path; }
    void setOverlayTarget(std::pair<int, int> target, bool hasTarget) {
        m_overlayTarget = target;
        m_hasOverlayTarget = hasTarget;
    }

    QSize sizeHint() const override;

signals:
    void cellClicked(int row, int col);
    void statusMessage(const QString& message);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QColor colorForCell(const Cell& cell) const;
    bool pixelToCell(const QPoint& pixel, int& row, int& col) const;

    Grid* m_grid;
    Robot* m_robot;
    Config m_config;
    CellType m_activeType;

    std::vector<std::pair<int, int>> m_overlayPath;
    std::pair<int, int> m_overlayTarget{-1, -1};
    bool m_hasOverlayTarget = false;
};
