#pragma once

#include <QMainWindow>
#include <QTimer>
#include "core/SpoutInput.h"
#include "core/ScreenConfig.h"
#include "core/Types.h"
#include "render/Compositor.h"
#include "render/OutputWindow.h"

namespace teleport {

class ScreenListPanel;
class PropertyPanel;
class OutputCanvasWidget;
class SpoutPreviewWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onRenderTick();
    void onScreenSelected(int index);
    void onAddQuad();
    void onAddPolygon();
    void onDeleteScreen(int index);
    void onScreenModified();
    void onNewProject();
    void onOpenProject();
    void onSaveProject();
    void onSaveProjectAs();
    void onToggleOutputWindow();
    void onOutputFullscreen(int screenIndex);

private:
    void setupUi();
    void setupMenus();
    void refreshUi();
    void refreshSpoutMenu();
    void updateTitle();

    // Core
    SpoutInput m_spoutInput;
    ScreenConfig m_screenConfig;
    Compositor m_compositor;
    OutputWindow* m_outputWindow = nullptr;

    // State
    int m_selectedScreen = -1;
    QString m_projectPath;
    bool m_dirty = false;
    int m_outputWidth = 1920;
    int m_outputHeight = 1080;
    bool m_spoutInitialized = false;
    int m_senderPollCounter = 0;

    // UI
    ScreenListPanel* m_screenList = nullptr;
    PropertyPanel* m_propertyPanel = nullptr;
    OutputCanvasWidget* m_canvasWidget = nullptr;
    SpoutPreviewWidget* m_previewWidget = nullptr;
    QMenu* m_spoutMenu = nullptr;
    QTimer m_renderTimer;
};

} // namespace teleport
