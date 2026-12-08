#include "openglwidget.h"

OpenGLWidget::OpenGLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{}

void OpenGLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    onInit();
    frameCount_ = 0;
    fpsTimer_.start();
}

void OpenGLWidget::resizeGL(int width, int height)
{
    onResize(width, qMax(1, height));
}

void OpenGLWidget::paintGL()
{
    onRender();

    ++frameCount_;
    if (fpsTimer_.elapsed() >= 1000) {
        const double fps = frameCount_ * 1000.0 / fpsTimer_.restart();
        frameCount_ = 0;
        emit fpsUpdated(fps);
    }
}
