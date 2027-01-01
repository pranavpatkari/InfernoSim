#pragma once

#include <QMainWindow>
#include <QTimer>
#include <memory>
#include <utility>
#include "../core/Grid.h"
#include "../core/Config.h"
#include "../core/Metrics.h"
#include "../core/MapGenerator.h"
#include "../simulation/Robot.h"
#include "../simulation/Simulation.h"
#include "../algorithms/AlgorithmType.h"
#include "GridWidget.h"

class QComboBox;
class QLabel;
class QSpinBox;

/**
 * @file MainWindow.h
 * @brief Top-level application window: menu bar, toolbar, sidebar,
 * central GridWidget, and status bar, per SRS section 16.
 *
 * Phase 2: MainWindow is now a thin GUI shell as planned in
 * readPhase1.md deviation #2. It owns a Simulation instance and only
 * forwards Play/Pause/Step/Reset/algorithm-selection to it, then
 * repaints GridWidget with the resulting state. No pathfinding or
 * target-choosing logic lives here anymore.
 *
 * Phase 4: MainWindow also owns a "baseline" grid snapshot (see
 * m_baselineGrid). "Generate Map" creates a fresh procedural layout and
 * saves it as the new baseline; "Reset" restores that baseline rather
 * than wiping to empty, so the same map can be rerun with a different
 * algorithm -- exactly what Phase 5's algorithm comparison will need.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onPlayPause();
    void onStep();
    void onReset();
    void onNewGrid();
    void onTick();
    void onCellTypeChanged(int index);
    void onAlgorithmChanged(int index);
    void onStatusMessage(const QString& message);
    void onGenerateMap();
    void onCellPainted(int row, int col);

private:
    void buildMenuBar();
    void buildToolBar();
    void buildSidebar();
    void buildCentralWidget();
    void buildStatusBar();
    void refreshStatus();
    void applyGeneratedMap(const MapGenerator::Result& result);

    Config m_config;
    Grid m_grid;
    Grid m_baselineGrid;                       // Phase 4: snapshot Reset restores
    std::pair<int, int> m_baselineStart;       // Phase 4: robot start Reset restores
    Robot m_robot;
    Metrics m_metrics;
    Simulation m_simulation;
    MapGenerator m_mapGenerator;

    GridWidget* m_gridWidget;
    QTimer m_timer;
    bool m_running;
    int m_tickCount;

    // Sidebar / toolbar controls
    QComboBox* m_cellTypeCombo;
    QComboBox* m_algorithmCombo;
    QSpinBox* m_rowsSpin;
    QSpinBox* m_colsSpin;

    // Status bar
    QLabel* m_statusLabel;
    QLabel* m_metricsLabel;
};
