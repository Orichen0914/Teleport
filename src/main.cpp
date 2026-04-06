#include <QApplication>
#include <QSurfaceFormat>
#include "editor/MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication::setAttribute(Qt::AA_ShareOpenGLContexts);

    QSurfaceFormat format;
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setSwapInterval(1);
    format.setDepthBufferSize(24);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    app.setApplicationName("Teleport");
    app.setApplicationVersion("0.1.0");
    app.setOrganizationName("Teleport");

    teleport::MainWindow window;
    window.resize(1400, 900);
    window.show();

    return app.exec();
}
