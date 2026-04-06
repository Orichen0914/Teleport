#include "editor/MainWindow.h"
#include "editor/ScreenListPanel.h"
#include "editor/PropertyPanel.h"
#include "editor/OutputCanvasWidget.h"
#include "editor/SpoutPreviewWidget.h"
#include "core/ProjectFile.h"

#include <QSplitter>
#include <QHBoxLayout>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QStatusBar>
#include <QGuiApplication>
#include <QScreen>
#include <QDebug>

namespace teleport {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setupUi();
    setupMenus();

    // Render timer at ~60fps
    connect(&m_renderTimer, &QTimer::timeout, this, &MainWindow::onRenderTick);
    m_renderTimer.start(16);

    updateTitle();
    statusBar()->showMessage("Ready - Waiting for Spout sender...");
}

MainWindow::~MainWindow()
{
    m_renderTimer.stop();

    if (m_outputWindow) {
        m_outputWindow->close();
        delete m_outputWindow;
    }
}

void MainWindow::setupUi()
{
    // Screen list panel (left)
    m_screenList = new ScreenListPanel;
    connect(m_screenList, &ScreenListPanel::screenSelected, this, &MainWindow::onScreenSelected);
    connect(m_screenList, &ScreenListPanel::addQuadRequested, this, &MainWindow::onAddQuad);
    connect(m_screenList, &ScreenListPanel::addPolygonRequested, this, &MainWindow::onAddPolygon);
    connect(m_screenList, &ScreenListPanel::deleteRequested, this, &MainWindow::onDeleteScreen);

    // Spout preview (top center)
    m_previewWidget = new SpoutPreviewWidget;
    m_previewWidget->setScreens(&m_screenConfig.screens());
    m_previewWidget->setMinimumHeight(200);
    connect(m_previewWidget, &SpoutPreviewWidget::sourceRegionModified, this, &MainWindow::onScreenModified);

    // Output canvas (bottom center)
    m_canvasWidget = new OutputCanvasWidget;
    m_canvasWidget->setScreens(&m_screenConfig.screens());
    m_canvasWidget->setCanvasSize(m_outputWidth, m_outputHeight);
    m_canvasWidget->setMinimumHeight(200);
    connect(m_canvasWidget, &OutputCanvasWidget::screenSelected, this, &MainWindow::onScreenSelected);
    connect(m_canvasWidget, &OutputCanvasWidget::screenModified, this, &MainWindow::onScreenModified);
    connect(m_canvasWidget, &OutputCanvasWidget::polygonFinished, this, [this]() {
        refreshUi();
    });

    // Property panel (right)
    m_propertyPanel = new PropertyPanel;
    connect(m_propertyPanel, &PropertyPanel::screenModified, this, &MainWindow::onScreenModified);

    // Center splitter
    auto* centerSplitter = new QSplitter(Qt::Vertical);
    centerSplitter->addWidget(m_previewWidget);
    centerSplitter->addWidget(m_canvasWidget);
    centerSplitter->setStretchFactor(0, 1);
    centerSplitter->setStretchFactor(1, 2);

    // Main layout
    auto* mainSplitter = new QSplitter(Qt::Horizontal);
    mainSplitter->addWidget(m_screenList);
    mainSplitter->addWidget(centerSplitter);
    mainSplitter->addWidget(m_propertyPanel);
    mainSplitter->setStretchFactor(0, 0);
    mainSplitter->setStretchFactor(1, 1);
    mainSplitter->setStretchFactor(2, 0);

    setCentralWidget(mainSplitter);
}

void MainWindow::setupMenus()
{
    // File menu
    auto* fileMenu = menuBar()->addMenu("&File");

    auto* newAct = fileMenu->addAction("&New", this, &MainWindow::onNewProject);
    newAct->setShortcut(QKeySequence::New);

    auto* openAct = fileMenu->addAction("&Open...", this, &MainWindow::onOpenProject);
    openAct->setShortcut(QKeySequence::Open);

    auto* saveAct = fileMenu->addAction("&Save", this, &MainWindow::onSaveProject);
    saveAct->setShortcut(QKeySequence::Save);

    fileMenu->addAction("Save &As...", this, &MainWindow::onSaveProjectAs);

    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", this, &QWidget::close);

    // View menu
    auto* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction("Toggle &Output Window", this, &MainWindow::onToggleOutputWindow);

    // Add fullscreen options for each display
    auto screens = QGuiApplication::screens();
    for (int i = 0; i < screens.size(); ++i) {
        auto* act = viewMenu->addAction(
            QString("Fullscreen on Display %1 (%2)")
                .arg(i + 1)
                .arg(screens[i]->name()),
            this, [this, i]() { onOutputFullscreen(i); });
        Q_UNUSED(act);
    }

    // Spout menu
    m_spoutMenu = menuBar()->addMenu("&Spout");
    refreshSpoutMenu();

    // Screens menu
    auto* screensMenu = menuBar()->addMenu("&Screens");
    screensMenu->addAction("Add &Quad", this, &MainWindow::onAddQuad);
    screensMenu->addAction("Add &Polygon", this, &MainWindow::onAddPolygon);
}

void MainWindow::refreshSpoutMenu()
{
    m_spoutMenu->clear();

    // "Auto (any sender)" option
    auto* autoAct = m_spoutMenu->addAction("Auto (any sender)", this, [this]() {
        m_spoutInput.selectSender("");
        statusBar()->showMessage("Spout: connecting to any sender...");
    });
    autoAct->setCheckable(true);
    autoAct->setChecked(m_spoutInput.senderName().isEmpty() || !m_spoutInput.isConnected());

    m_spoutMenu->addSeparator();

    // List available senders
    auto senders = m_spoutInput.availableSenders();
    if (senders.isEmpty()) {
        m_spoutMenu->addAction("(no senders found)")->setEnabled(false);
    } else {
        QString currentSender = m_spoutInput.senderName();
        for (const auto& name : senders) {
            auto* act = m_spoutMenu->addAction(name, this, [this, name]() {
                m_spoutInput.selectSender(name);
                statusBar()->showMessage(QString("Spout: switching to %1...").arg(name));
            });
            act->setCheckable(true);
            act->setChecked(name == currentSender);
        }
    }

    m_spoutMenu->addSeparator();
    m_spoutMenu->addAction("Refresh list", this, &MainWindow::refreshSpoutMenu);
}

void MainWindow::onRenderTick()
{
    if (!m_previewWidget) return;

    m_previewWidget->makeCurrent();

    // One-time initialization
    if (!m_spoutInitialized) {
        m_spoutInput.initialize();
        m_compositor.initialize(m_outputWidth, m_outputHeight);
        m_spoutInitialized = true;
        qDebug() << "Spout and compositor initialized";
    }

    // Receive Spout frame
    bool received = m_spoutInput.receiveFrame();

    // Always update the preview texture if we have a valid one
    if (m_spoutInput.textureId() != 0 && m_spoutInput.width() > 0) {
        m_previewWidget->setSpoutTexture(
            m_spoutInput.textureId(),
            m_spoutInput.width(),
            m_spoutInput.height());
    }

    if (m_spoutInput.isConnected()) {
        statusBar()->showMessage(
            QString("Spout: %1 (%2x%3) [tex:%4] %5")
                .arg(m_spoutInput.senderName())
                .arg(m_spoutInput.width())
                .arg(m_spoutInput.height())
                .arg(m_spoutInput.textureId())
                .arg(received ? "OK" : "no frame"));
    } else {
        // Show available senders in status bar for debugging
        m_senderPollCounter++;
        if (m_senderPollCounter % 120 == 0) { // every ~2 seconds
            auto senders = m_spoutInput.availableSenders();
            if (senders.isEmpty()) {
                statusBar()->showMessage("No Spout senders found. Is OBS Spout plugin active?");
            } else {
                statusBar()->showMessage(
                    QString("Found %1 sender(s): %2 - waiting to connect...")
                        .arg(senders.size())
                        .arg(senders.join(", ")));
            }
        }
    }

    // Composite
    m_compositor.compose(m_spoutInput.textureId(), m_screenConfig.screens());
    m_canvasWidget->setCompositorTexture(m_compositor.outputTextureId());

    // Update output window
    if (m_outputWindow && m_outputWindow->isVisible()) {
        m_outputWindow->setOutputTexture(m_compositor.outputTextureId());
        m_outputWindow->update();
    }

    m_previewWidget->doneCurrent();

    // Trigger repaints
    m_previewWidget->update();
    m_canvasWidget->update();
}

void MainWindow::onScreenSelected(int index)
{
    m_selectedScreen = index;
    m_canvasWidget->setSelectedScreen(index);
    m_previewWidget->setSelectedScreen(index);

    if (index >= 0 && index < m_screenConfig.count()) {
        m_propertyPanel->setScreen(&m_screenConfig.screen(index));
    } else {
        m_propertyPanel->clearScreen();
    }

    m_screenList->refreshList(m_screenConfig.screens(), index);
}

void MainWindow::onAddQuad()
{
    if (!m_screenConfig.canAdd()) {
        QMessageBox::warning(this, "Limit Reached", "Maximum 10 screens allowed.");
        return;
    }

    int idx = m_screenConfig.addScreen(ScreenShape::Quad);
    m_dirty = true;
    onScreenSelected(idx);
    refreshUi();
}

void MainWindow::onAddPolygon()
{
    if (!m_screenConfig.canAdd()) {
        QMessageBox::warning(this, "Limit Reached", "Maximum 10 screens allowed.");
        return;
    }

    int idx = m_screenConfig.addScreen(ScreenShape::Polygon);
    m_dirty = true;
    onScreenSelected(idx);

    // Enter polygon drawing mode
    m_canvasWidget->beginPolygonDrawing();
    statusBar()->showMessage("Click to place vertices. Double-click or Enter to finish. Escape to cancel.");
}

void MainWindow::onDeleteScreen(int index)
{
    if (index < 0 || index >= m_screenConfig.count()) return;

    m_screenConfig.removeScreen(index);
    m_dirty = true;

    if (m_selectedScreen >= m_screenConfig.count()) {
        m_selectedScreen = m_screenConfig.count() - 1;
    }
    onScreenSelected(m_selectedScreen);
    refreshUi();
}

void MainWindow::onScreenModified()
{
    m_dirty = true;
    updateTitle();

    // Refresh property panel if vertex positions changed
    if (m_selectedScreen >= 0 && m_selectedScreen < m_screenConfig.count()) {
        // Don't call setScreen here to avoid feedback loops -
        // property panel already has a pointer to the screen
    }

    m_screenList->refreshList(m_screenConfig.screens(), m_selectedScreen);
}

void MainWindow::refreshUi()
{
    m_screenList->refreshList(m_screenConfig.screens(), m_selectedScreen);
    updateTitle();
}

void MainWindow::updateTitle()
{
    QString title = "Teleport";
    if (!m_projectPath.isEmpty()) {
        title += " - " + QFileInfo(m_projectPath).fileName();
    } else {
        title += " - Untitled";
    }
    if (m_dirty) title += " *";
    setWindowTitle(title);
}

void MainWindow::onNewProject()
{
    if (m_dirty) {
        auto result = QMessageBox::question(this, "Unsaved Changes",
            "Save changes before creating a new project?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

        if (result == QMessageBox::Save) onSaveProject();
        else if (result == QMessageBox::Cancel) return;
    }

    m_screenConfig.clear();
    m_selectedScreen = -1;
    m_projectPath.clear();
    m_dirty = false;
    onScreenSelected(-1);
    refreshUi();
}

void MainWindow::onOpenProject()
{
    if (m_dirty) {
        auto result = QMessageBox::question(this, "Unsaved Changes",
            "Save changes before opening another project?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

        if (result == QMessageBox::Save) onSaveProject();
        else if (result == QMessageBox::Cancel) return;
    }

    QString path = QFileDialog::getOpenFileName(this, "Open Project",
        QString(), "Teleport Projects (*.teleport);;All Files (*)");
    if (path.isEmpty()) return;

    ProjectData data;
    if (!ProjectFile::load(path, data)) {
        QMessageBox::critical(this, "Error", "Failed to load project file.");
        return;
    }

    m_screenConfig.clear();
    for (auto& s : data.screens) {
        m_screenConfig.screens().push_back(std::move(s));
    }

    m_outputWidth = data.outputWidth;
    m_outputHeight = data.outputHeight;
    m_canvasWidget->setCanvasSize(m_outputWidth, m_outputHeight);
    m_compositor.resize(m_outputWidth, m_outputHeight);

    if (!data.spoutSenderName.isEmpty()) {
        m_spoutInput.selectSender(data.spoutSenderName);
    }

    m_projectPath = path;
    m_dirty = false;
    m_selectedScreen = -1;
    onScreenSelected(-1);
    refreshUi();
    statusBar()->showMessage("Project loaded: " + path);
}

void MainWindow::onSaveProject()
{
    if (m_projectPath.isEmpty()) {
        onSaveProjectAs();
        return;
    }

    ProjectData data;
    data.outputWidth = m_outputWidth;
    data.outputHeight = m_outputHeight;
    data.spoutSenderName = m_spoutInput.senderName();
    data.screens = m_screenConfig.screens();

    if (ProjectFile::save(m_projectPath, data)) {
        m_dirty = false;
        updateTitle();
        statusBar()->showMessage("Project saved: " + m_projectPath);
    } else {
        QMessageBox::critical(this, "Error", "Failed to save project.");
    }
}

void MainWindow::onSaveProjectAs()
{
    QString path = QFileDialog::getSaveFileName(this, "Save Project As",
        m_projectPath.isEmpty() ? "project.teleport" : m_projectPath,
        "Teleport Projects (*.teleport);;All Files (*)");
    if (path.isEmpty()) return;

    m_projectPath = path;
    onSaveProject();
}

void MainWindow::onToggleOutputWindow()
{
    if (!m_outputWindow) {
        m_outputWindow = new OutputWindow;
        m_outputWindow->resize(800, 600);
    }

    if (m_outputWindow->isVisible()) {
        m_outputWindow->close();
    } else {
        m_outputWindow->show();
    }
}

void MainWindow::onOutputFullscreen(int screenIndex)
{
    if (!m_outputWindow) {
        m_outputWindow = new OutputWindow;
    }

    m_outputWindow->goFullscreen(screenIndex);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_dirty) {
        auto result = QMessageBox::question(this, "Unsaved Changes",
            "Save changes before closing?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

        if (result == QMessageBox::Save) {
            onSaveProject();
            event->accept();
        } else if (result == QMessageBox::Cancel) {
            event->ignore();
        } else {
            event->accept();
        }
    }

    if (event->isAccepted()) {
        m_renderTimer.stop();
        if (m_outputWindow) {
            m_outputWindow->close();
        }
    }
}

} // namespace teleport
