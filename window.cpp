#include "window.h"

#include "fractalwidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QSlider>
#include <QVBoxLayout>

Window::Window()
{
    setWindowTitle(QStringLiteral("Треугольник Серпинского"));

    auto *canvas = new FractalWidget(this);
    auto *depthLabel = new QLabel(QStringLiteral("&Глубина"), this);
    auto *depthSlider = new QSlider(Qt::Horizontal, this);
    depthSlider->setRange(0, FractalWidget::maxDepth);
    depthSlider->setValue(FractalWidget::initialDepth);
    depthLabel->setBuddy(depthSlider);

    auto *depthValue = new QLabel(QString::number(depthSlider->value()), this);
    depthValue->setMinimumWidth(depthValue->fontMetrics().horizontalAdvance(
        QString::number(depthSlider->maximum())));
    auto *fpsLabel = new QLabel(QStringLiteral("FPS: —"), this);

    auto *controls = new QHBoxLayout;
    controls->setContentsMargins(12, 8, 12, 8);
    controls->addWidget(depthLabel);
    controls->addWidget(depthSlider, 1);
    controls->addWidget(depthValue);
    controls->addSpacing(16);
    controls->addWidget(fpsLabel);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(canvas, 1);
    layout->addLayout(controls);

    connect(depthSlider, &QSlider::valueChanged, canvas, &FractalWidget::setDepth);
    connect(depthSlider, &QSlider::valueChanged, depthValue, [depthValue](int depth) {
        depthValue->setText(QString::number(depth));
    });
    connect(canvas, &FractalWidget::fpsUpdated, fpsLabel, [fpsLabel](double fps) {
        fpsLabel->setText(QStringLiteral("FPS: %1").arg(fps, 0, 'f', 1));
    });
}
