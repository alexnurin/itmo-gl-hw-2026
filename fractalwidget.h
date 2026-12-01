#pragma once

#include "openglwidget.h"

#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QPointF>

#include <memory>
#include <optional>

class FractalWidget : public OpenGLWidget
{
public:
    static constexpr int initialDepth = 5;
    static constexpr int maxDepth = 12;

    explicit FractalWidget(QWidget *parent = nullptr);
    ~FractalWidget() override;

    void setDepth(int depth);

private:
    void onInit() override;
    void onRender() override;
    void releaseGlResources();

    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

    qreal viewportSize() const;
    QPointF viewPosition(const QPointF &position) const;

    QOpenGLVertexArrayObject vertexArray_;
    std::unique_ptr<QOpenGLShaderProgram> program_;
    int depth_ = initialDepth;
    QPointF center_;
    qreal zoom_ = 1.0;
    std::optional<QPointF> dragPosition_;
};
