#include "window.h"

#include <QApplication>
#include <QSurfaceFormat>

int main(int argc, char *argv[])
{
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setProfile(QSurfaceFormat::CoreProfile);
#ifdef Q_OS_MACOS
    format.setVersion(4, 1);
#else
    format.setVersion(3, 3);
#endif
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    Window window;
    window.resize(920, 700);
    window.show();
    return app.exec();
}
