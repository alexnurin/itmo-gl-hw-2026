#pragma once

#include <QElapsedTimer>
#include <QOpenGLFunctions>
#include <QOpenGLWidget>

class OpenGLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit OpenGLWidget(QWidget *parent = nullptr);

signals:
    void fpsUpdated(double fps);

protected:
    virtual void onInit() = 0;
    virtual void onRender() = 0;
    virtual void onResize(int width, int height) = 0;

private:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;

    QElapsedTimer fpsTimer_;
    quint64 frameCount_ = 0;
};
