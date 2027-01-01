#include "MainWindow.h"

#include <QMenuBar>
#include <QToolBar>
#include <QAction>
#include <QDockWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QWidget>
#include <QScrollArea>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      m_config(),
      m_grid(m_config.gridRows, m_config.gridCols),
      m_baselineGrid(m_config.gridRows, m_config.gridCols),
      m_baselineStart(m_config.gridRows / 2, m_config.gridCols / 2),
      m_robot(m_config.gridRows / 2, m_config.gridCols / 2, m_config),
      m_metrics(),
      m_simulation(&m_grid, &m_robot, &m_metrics, m_config),
      m_gridWidget(nullptr),
      m_running(false),
      m_tickCount(0),
      m_cellTypeCombo(nullptr),
      m_algorithmCombo(nullptr),
      m_rowsSpin(nullptr),
      m_colsSpin(nullptr),
      m_statusLabel(nullptr),
      m_metricsLabel(nullptr) {
    setWindowTitle("InfernoSim - Autonomous Fire Rescue Robot Simulator");

    buildMenuBar();
    buildToolBar();
    buildCentralWidget();
    buildSidebar();
    buildStatusBar();

    m_timer.setInterval(m_config.tickIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &MainWindow::onTick);

    // Phase 4: open with a fully populated procedurally generated map
    // rather than an empty grid needing manual painting.
    MapGenerator::Options options = MapGenerator::Options::defaultsForGridSize(m_grid.rows(), m_grid.cols());
    MapGenerator::Result result = m_mapGenerator.generate(m_grid, options);
    applyGeneratedMap(result);

    refreshStatus();
    resize(1100, 750);
}

void MainWindow::buildMenuBar() {
    QMenu* fileMenu = menuBar()->addMenu("&File");
    QAction* exitAction = fileMenu->addAction("E&xit");
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    QMenu* simMenu = menuBar()->addMenu("&Simulation");
    QAction* playAction = simMenu->addAction("&Play / Pause");
    connect(playAction, &QAction::triggered, this, &MainWindow::onPlayPause);
    QAction* stepAction = simMenu->addAction("&Step");
    connect(stepAction, &QAction::triggered, this, &MainWindow::onStep);
    QAction* resetAction = simMenu->addAction("&Reset");
    connect(resetAction, &QAction::triggered, this, &MainWindow::onReset);

    QMenu* helpMenu = menuBar()->addMenu("&Help");
    QAction* aboutAction = helpMenu->addAction("&About InfernoSim");
    connect(aboutAction, &QAction::triggered, this, [this]() {
        onStatusMessage("InfernoSim - procedurally generated fire rescue simulation.");
    });
}

void MainWindow::buildToolBar() {
    QToolBar* toolBar = addToolBar("Main Toolbar");
    toolBar->setMovable(false);

    QAction* playAction = toolBar->addAction("Play / Pause");
    connect(playAction, &QAction::triggered, this, &MainWindow::onPlayPause);

    QAction* stepAction = toolBar->addAction("Step");
    connect(stepAction, &QAction::triggered, this, &MainWindow::onStep);

    QAction* resetAction = toolBar->addAction("Reset");
    connect(resetAction, &QAction::triggered, this, &MainWindow::onReset);

    QAction* generateAction = toolBar->addAction("Generate Map");
    connect(generateAction, &QAction::triggered, this, &MainWindow::onGenerateMap);

    toolBar->addSeparator();

    toolBar->addWidget(new QLabel(" Paint: "));
    m_cellTypeCombo = new QComboBox();
    m_cellTypeCombo->addItem("Wall", static_cast<int>(CellType::Wall));
    m_cellTypeCombo->addItem("Fire", static_cast<int>(CellType::Fire));
    m_cellTypeCombo->addItem("Smoke", static_cast<int>(CellType::Smoke));
    m_cellTypeCombo->addItem("Victim", static_cast<int>(CellType::Victim));
    m_cellTypeCombo->addItem("Water", static_cast<int>(CellType::Water));
    m_cellTypeCombo->addItem("Recharge Station", static_cast<int>(CellType::RechargeStation));
    m_cellTypeCombo->addItem("Exit", static_cast<int>(CellType::Goal));
    m_cellTypeCombo->addItem("Smoke Detector", static_cast<int>(CellType::SmokeDetector));
    m_cellTypeCombo->addItem("Empty (Eraser)", static_cast<int>(CellType::Empty));
    connect(m_cellTypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onCellTypeChanged);
    toolBar->addWidget(m_cellTypeCombo);

    toolBar->addSeparator();
    toolBar->addWidget(new QLabel(" Algorithm: "));
    m_algorithmCombo = new QComboBox();
    m_algorithmCombo->addItem("A-Star", static_cast<int>(AlgorithmType::AStar));
    m_algorithmCombo->addItem("Dijkstra", static_cast<int>(AlgorithmType::Dijkstra));
    m_algorithmCombo->addItem("BFS", static_cast<int>(AlgorithmType::BFS));
    m_algorithmCombo->addItem("DFS", static_cast<int>(AlgorithmType::DFS));
    m_algorithmCombo->addItem("IDDFS", static_cast<int>(AlgorithmType::IDDFS));
    connect(m_algorithmCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onAlgorithmChanged);
    toolBar->addWidget(m_algorithmCombo);
}

void MainWindow::buildCentralWidget() {
    m_gridWidget = new GridWidget(&m_grid, &m_robot, m_config, this);
    m_gridWidget->setActiveCellType(CellType::Wall);
    connect(m_gridWidget, &GridWidget::statusMessage, this, &MainWindow::onStatusMessage);
    connect(m_gridWidget, &GridWidget::cellClicked, this, &MainWindow::onCellPainted);

    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidget(m_gridWidget);
    scrollArea->setWidgetResizable(false);
    setCentralWidget(scrollArea);
}

void MainWindow::buildSidebar() {
    auto* dock = new QDockWidget("Simulation Controls", this);
    dock->setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);

    auto* panel = new QWidget();
    auto* layout = new QFormLayout(panel);

    m_rowsSpin = new QSpinBox();
    m_rowsSpin->setRange(5, 100);
    m_rowsSpin->setValue(m_config.gridRows);
    layout->addRow("Rows", m_rowsSpin);

    m_colsSpin = new QSpinBox();
    m_colsSpin->setRange(5, 100);
    m_colsSpin->setValue(m_config.gridCols);
    layout->addRow("Columns", m_colsSpin);

    auto* newGridButton = new QPushButton("New Grid");
    connect(newGridButton, &QPushButton::clicked, this, &MainWindow::onNewGrid);
    layout->addRow(newGridButton);

    auto* generateButton = new QPushButton("Generate Map");
    connect(generateButton, &QPushButton::clicked, this, &MainWindow::onGenerateMap);
    layout->addRow(generateButton);

    auto* note = new QLabel(
        "Phase 4: full procedural maps.\n"
        "'Generate Map' creates a fresh random\n"
        "layout (walls/victims/stations/exits/\n"
        "detectors, all spaced apart, always\n"
        "reachable). 'Reset' reruns the SAME\n"
        "map -- handy for comparing algorithms.\n"
        "'New Grid' wipes to a blank canvas at\n"
        "the chosen size for manual painting.\n"
        "Robot picks up the nearest Victim, then\n"
        "carries it to the nearest Exit before\n"
        "the rescue counts. Smoke detectors ring\n"
        "red when fire/smoke is nearby.\n"
        "Left-click paints, right-click erases.");
    note->setWordWrap(true);
    layout->addRow(note);

    panel->setLayout(layout);
    dock->setWidget(panel);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
}

void MainWindow::buildStatusBar() {
    m_statusLabel = new QLabel("Ready.");
    m_metricsLabel = new QLabel();
    statusBar()->addWidget(m_statusLabel, 1);
    statusBar()->addPermanentWidget(m_metricsLabel);
}

void MainWindow::onPlayPause() {
    m_running = !m_running;
    if (m_running) {
        m_timer.start();
        onStatusMessage("Simulation running.");
    } else {
        m_timer.stop();
        onStatusMessage("Simulation paused.");
    }
}

void MainWindow::onStep() {
    onTick();
}

void MainWindow::onReset() {
    m_timer.stop();
    m_running = false;
    m_tickCount = 0;
    // Phase 4: restore the baseline snapshot rather than wiping to
    // Empty, so the exact same map can be rerun (e.g. with a different
    // algorithm) instead of losing the layout every time.
    m_grid = m_baselineGrid;
    m_simulation.reset(m_baselineStart.first, m_baselineStart.second);
    m_gridWidget->setOverlayPath({});
    m_gridWidget->setOverlayTarget({-1, -1}, false);
    m_gridWidget->update();
    refreshStatus();
    onStatusMessage("Simulation reset to the current map.");
}

void MainWindow::onNewGrid() {
    m_timer.stop();
    m_running = false;
    m_grid.resize(m_rowsSpin->value(), m_colsSpin->value());
    m_baselineGrid = m_grid; // both blank at the new size
    m_baselineStart = {m_grid.rows() / 2, m_grid.cols() / 2};
    m_simulation.reset(m_baselineStart.first, m_baselineStart.second);
    m_gridWidget->setOverlayPath({});
    m_gridWidget->setOverlayTarget({-1, -1}, false);
    m_gridWidget->updateGeometry();
    m_gridWidget->resize(m_gridWidget->sizeHint());
    m_gridWidget->update();
    onStatusMessage("New blank grid created -- paint it manually or click Generate Map.");
}

void MainWindow::onGenerateMap() {
    m_timer.stop();
    m_running = false;
    MapGenerator::Options options =
        MapGenerator::Options::defaultsForGridSize(m_grid.rows(), m_grid.cols());
    MapGenerator::Result result = m_mapGenerator.generate(m_grid, options);
    applyGeneratedMap(result);
}

void MainWindow::applyGeneratedMap(const MapGenerator::Result& result) {
    m_baselineGrid = m_grid;
    m_baselineStart = result.robotStart;
    m_tickCount = 0;
    m_simulation.reset(result.robotStart.first, result.robotStart.second);
    m_gridWidget->setOverlayPath({});
    m_gridWidget->setOverlayTarget({-1, -1}, false);
    m_gridWidget->update();
    refreshStatus();
    if (result.fullyConnected) {
        onStatusMessage("New map generated -- all amenities reachable.");
    } else {
        onStatusMessage("New map generated -- some amenities may be unreachable, try regenerating.");
    }
}

void MainWindow::onCellPainted(int /*row*/, int /*col*/) {
    // Phase 4: manual edits become part of the baseline too, so Reset
    // preserves hand-painted tweaks instead of reverting them.
    m_baselineGrid = m_grid;
}

void MainWindow::onTick() {
    TickStatus status = m_simulation.tick();
    ++m_tickCount;

    switch (status) {
        case TickStatus::Moved:
            onStatusMessage("Robot moving...");
            break;
        case TickStatus::VictimPickedUp:
            onStatusMessage("Victim picked up -- heading to the nearest Exit.");
            break;
        case TickStatus::VictimRescued:
            onStatusMessage(QString("Victim delivered to Exit! %1 remaining.")
                                 .arg(m_simulation.victimsRemaining()));
            break;
        case TickStatus::ArrivedAtStation:
            onStatusMessage("Robot arrived at station.");
            break;
        case TickStatus::Charging:
            onStatusMessage(QString("Charging... battery %1%")
                                 .arg(static_cast<int>(m_robot.battery())));
            break;
        case TickStatus::Refilling:
            onStatusMessage(QString("Refilling water... %1%")
                                 .arg(static_cast<int>(m_robot.water())));
            break;
        case TickStatus::NoPathFound:
            m_timer.stop();
            m_running = false;
            onStatusMessage(QString("%1 found no reachable target. Simulation paused.")
                                 .arg(algorithmTypeToString(m_simulation.algorithm())));
            break;
        case TickStatus::BatteryDepleted:
            m_timer.stop();
            m_running = false;
            onStatusMessage("Robot battery depleted. Simulation halted.");
            break;
        case TickStatus::RobotDestroyed:
            m_timer.stop();
            m_running = false;
            onStatusMessage("Robot destroyed by fire! Simulation halted.");
            break;
        case TickStatus::Idle:
            break;
    }

    m_gridWidget->setOverlayPath(m_simulation.currentPath());
    m_gridWidget->setOverlayTarget(m_simulation.currentTarget(), m_simulation.hasTarget());
    m_gridWidget->update();
    refreshStatus();
}

void MainWindow::onCellTypeChanged(int /*index*/) {
    CellType type = static_cast<CellType>(m_cellTypeCombo->currentData().toInt());
    m_gridWidget->setActiveCellType(type);
}

void MainWindow::onAlgorithmChanged(int /*index*/) {
    AlgorithmType type = static_cast<AlgorithmType>(m_algorithmCombo->currentData().toInt());
    m_simulation.setAlgorithm(type);
    onStatusMessage(QString("Algorithm switched to %1.").arg(algorithmTypeToString(type)));
}

void MainWindow::onStatusMessage(const QString& message) {
    m_statusLabel->setText(message);
}

void MainWindow::refreshStatus() {
    QString metricsText = QString("Tick: %1 | Algo: %2 | Battery: %3% | Water: %4% | "
                                   "Victims: %5 saved / %6 left%7 | Fire: %8 | Smoke: %9 | "
                                   "Nodes: %10 | Plan: %11ms")
                               .arg(m_tickCount)
                               .arg(algorithmTypeToString(m_simulation.algorithm()))
                               .arg(static_cast<int>(m_robot.battery()))
                               .arg(static_cast<int>(m_robot.water()))
                               .arg(m_robot.victimsSaved())
                               .arg(m_simulation.victimsRemaining())
                               .arg(m_robot.isCarryingVictim() ? " (carrying 1)" : "")
                               .arg(m_metrics.fireCells)
                               .arg(m_metrics.smokeCells)
                               .arg(m_metrics.nodesExplored)
                               .arg(m_metrics.executionTimeMs, 0, 'f', 2);
    m_metricsLabel->setText(metricsText);
}
