#include "fractalwidget.h"

#include <QDebug>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QVector2D>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <utility>

FractalWidget::FractalWidget(QWidget *parent)
    : OpenGLWidget(parent)
{
    setCursor(Qt::OpenHandCursor);
    connect(this, &QOpenGLWidget::frameSwapped, this, [this] { update(); });
}

FractalWidget::~FractalWidget()
{
    releaseGlResources();
}

void FractalWidget::setDepth(int depth)
{
    depth_ = std::clamp(depth, 0, maxDepth);
    update();
}

void FractalWidget::onInit()
{
    auto program = std::make_unique<QOpenGLShaderProgram>();
    if (!program->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/sierpinski.vs")
        || !program->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/sierpinski.fs")
        || !program->link()) {
        qCritical().noquote() << "Could not build the Sierpinski shader:" << program->log();
        return;
    }
    if (!vertexArray_.create()) {
        qCritical("Could not create the OpenGL vertex array");
        return;
    }

    program_ = std::move(program);
    connect(context(), &QOpenGLContext::aboutToBeDestroyed,
            this, &FractalWidget::releaseGlResources);
}

void FractalWidget::onRender()
{
    if (!program_) {
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }

    const qreal size = viewportSize();
    program_->bind();
    program_->setUniformValue("viewportScale", QVector2D(width() / size, height() / size));
    program_->setUniformValue("center", QVector2D(center_));
    program_->setUniformValue("zoom", GLfloat(zoom_));
    program_->setUniformValue("depth", depth_);

    QOpenGLVertexArrayObject::Binder vertices(&vertexArray_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    program_->release();
}

void FractalWidget::releaseGlResources()
{
    if (!program_)
        return;

    disconnect(context(), &QOpenGLContext::aboutToBeDestroyed,
               this, &FractalWidget::releaseGlResources);
    makeCurrent();
    program_.reset();
    vertexArray_.destroy();
    doneCurrent();
}

qreal FractalWidget::viewportSize() const
{
    return std::max(1, std::min(width(), height()));
}

QPointF FractalWidget::viewPosition(const QPointF &position) const
{
    return QPointF(position.x() - width() / 2.0, height() / 2.0 - position.y()) / viewportSize();
}

void FractalWidget::wheelEvent(QWheelEvent *event)
{
    const int scroll = event->pixelDelta().isNull() ? event->angleDelta().y() : event->pixelDelta().y();
    if (scroll == 0) {
        event->ignore();
        return;
    }

    const qreal nextZoom = std::clamp(zoom_ * std::pow(1.25, scroll / 120.0), 0.25, 4096.0);
    const QPointF cursor = viewPosition(event->position());

    center_ += cursor / zoom_ - cursor / nextZoom;
    zoom_ = nextZoom;
    update();
    event->accept();
}

void FractalWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        OpenGLWidget::mousePressEvent(event);
        return;
    }

    dragPosition_ = event->position();
    setCursor(Qt::ClosedHandCursor);
    event->accept();
}

void FractalWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!dragPosition_) {
        OpenGLWidget::mouseMoveEvent(event);
        return;
    }

    center_ += (viewPosition(*dragPosition_) - viewPosition(event->position())) / zoom_;
    dragPosition_ = event->position();
    update();
    event->accept();
}

void FractalWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        OpenGLWidget::mouseReleaseEvent(event);
        return;
    }

    dragPosition_.reset();
    setCursor(Qt::OpenHandCursor);
    event->accept();
}
