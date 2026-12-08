#include "window.h"

#include "gltfmesh.h"
#include "openglwidget.h"
#include "ssao.h"

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFocusEvent>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QOpenGLBuffer>
#include <QOpenGLContext>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QSet>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>

namespace {

struct ViewMesh
{
    QOpenGLVertexArrayObject vao;
    QOpenGLBuffer buffer{QOpenGLBuffer::VertexBuffer};
    int indexOffset = 0;
    int indexCount = 0;

    void destroy()
    {
        vao.destroy();
        buffer.destroy();
    }
};

class MorphView : public OpenGLWidget
{
public:
    explicit MorphView(QWidget *parent) : OpenGLWidget(parent)
    {
        setFocusPolicy(Qt::StrongFocus);
        connect(this, &QOpenGLWidget::frameSwapped, this, [this] { update(); });
    }

    ~MorphView() override
    {
        releaseResources();
    }

    float morph = 0.0f;
    float directional = 0.8f;
    float spot = 0.9f;
    float cone = 22.0f;
    Ssao ssao;

private:
    void onInit() override
    {
        glClearColor(0.08f, 0.09f, 0.11f, 1.0f);
        auto program = std::make_unique<QOpenGLShaderProgram>();
        if (!program->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/morph.vs") ||
            !program->addShaderFromSourceFile(QOpenGLShader::Fragment, ":/shaders/morph.fs") ||
            !program->link()) {
            qCritical("Could not link shaders: %s", qPrintable(program->log()));
            return;
        }

        if (!loadMesh(cube_, ":/models/cube.gltf") ||
            !loadMesh(arch_, ":/models/arch.gltf") || !ssao.initialize())
            return;

        program_ = std::move(program);

        connect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &MorphView::releaseResources);
        frameTime_.start();
    }

    void onResize(int width, int height) override
    {
        projection_.setToIdentity();
        projection_.perspective(50.0f, float(width) / height, 0.1f, 100.0f);
    }

    void onRender() override
    {
        const GLuint target = defaultFramebufferObject();
        if (!program_ || !ssao.bindScene(size() * devicePixelRatioF())) {
            glBindFramebuffer(GL_FRAMEBUFFER, target);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            return;
        }

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const auto forward = direction();
        moveCamera(forward);
        QMatrix4x4 view;
        view.lookAt(eye_, eye_ + forward, up_);

        program_->bind();
        program_->setUniformValue("mvp", projection_ * view);
        program_->setUniformValue("viewNormalMatrix", view.normalMatrix());
        program_->setUniformValue("eye", eye_);
        program_->setUniformValue("spotDirection", forward);
        program_->setUniformValue("directionalIntensity", directional);
        program_->setUniformValue("spotIntensity", spot);
        program_->setUniformValue("outerCone", std::cos(qDegreesToRadians(cone)));
        program_->setUniformValue("innerCone", std::cos(qDegreesToRadians(cone * 0.8f)));

        program_->setUniformValue("morph", 0.0f);
        program_->setUniformValue("material", QVector3D(0.52f, 0.47f, 0.40f));
        drawMesh(arch_);
        program_->setUniformValue("morph", morph);
        program_->setUniformValue("material", QVector3D(0.35f, 0.55f, 0.75f));
        drawMesh(cube_);
        program_->release();

        ssao.present(target, projection_);
    }

    bool loadMesh(ViewMesh &mesh, const QString &path)
    {
        const auto model = loadGltfMesh(path);
        if (!model || !mesh.vao.create() || !mesh.buffer.create()) {
            qCritical("Could not load mesh: %s", qPrintable(path));
            return false;
        }

        QOpenGLVertexArrayObject::Binder bind(&mesh.vao);
        mesh.buffer.bind();
        mesh.buffer.allocate(model->data.constData(), static_cast<int>(model->data.size()));
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.buffer.bufferId());
        bindAttribute(0, model->positions);
        bindAttribute(1, model->normals);
        mesh.indexOffset = model->indices.offset;
        mesh.indexCount = model->indices.count;
        return true;
    }

    void drawMesh(ViewMesh &mesh)
    {
        QOpenGLVertexArrayObject::Binder bind(&mesh.vao);
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_SHORT,
                       reinterpret_cast<const void *>(quintptr(mesh.indexOffset)));
    }

    void bindAttribute(GLuint location, const GltfAccessor &attribute)
    {
        glEnableVertexAttribArray(location);
        glVertexAttribPointer(location, 3, GL_FLOAT, GL_FALSE, attribute.stride,
                              reinterpret_cast<const void *>(quintptr(attribute.offset)));
    }

    void releaseResources()
    {
        if (!context())
            return;
        disconnect(context(), &QOpenGLContext::aboutToBeDestroyed, this, &MorphView::releaseResources);
        makeCurrent();
        program_.reset();
        ssao.release();
        arch_.destroy();
        cube_.destroy();
        doneCurrent();
    }

    QVector3D direction() const
    {
        const float horizontal = std::cos(pitch_);
        return {std::sin(yaw_) * horizontal, std::sin(pitch_), -std::cos(yaw_) * horizontal};
    }

    void moveCamera(const QVector3D &forward)
    {
        const float seconds = float(qMin(frameTime_.restart(), qint64(50))) / 1000.0f;
        const auto axis = [this](int positive, int negative) {
            return float(int(keys_.contains(positive)) - int(keys_.contains(negative)));
        };
        const auto right = QVector3D::crossProduct(forward, up_).normalized();
        const auto movement = forward * axis(Qt::Key_W, Qt::Key_S) +
                              right * axis(Qt::Key_D, Qt::Key_A) +
                              up_ * axis(Qt::Key_E, Qt::Key_Q);
        if (!movement.isNull())
            eye_ += movement.normalized() * (2.5f * seconds);
    }

    void keyPressEvent(QKeyEvent *event) override
    {
        keys_.insert(event->key());
    }

    void keyReleaseEvent(QKeyEvent *event) override
    {
        if (!event->isAutoRepeat())
            keys_.remove(event->key());
    }

    void focusOutEvent(QFocusEvent *event) override
    {
        keys_.clear();
        lastMouse_.reset();
        OpenGLWidget::focusOutEvent(event);
    }

    void mousePressEvent(QMouseEvent *event) override
    {
        setFocus(Qt::MouseFocusReason);
        if (event->button() == Qt::RightButton)
            lastMouse_ = event->position();
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        if (!lastMouse_)
            return;
        const auto delta = event->position() - *lastMouse_;
        lastMouse_ = event->position();
        yaw_ += float(delta.x()) * 0.005f;
        pitch_ = std::clamp(pitch_ - float(delta.y()) * 0.005f, -1.55f, 1.55f);
    }

    void mouseReleaseEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::RightButton)
            lastMouse_.reset();
    }

    ViewMesh cube_;
    ViewMesh arch_;
    std::unique_ptr<QOpenGLShaderProgram> program_;

    QMatrix4x4 projection_;
    QElapsedTimer frameTime_;
    QSet<int> keys_;
    std::optional<QPointF> lastMouse_;
    const QVector3D up_{0.0f, 1.0f, 0.0f};
    QVector3D eye_{3.0f, 1.9f, 4.8f};
    float yaw_ = -0.56f;
    float pitch_ = -0.32f;
};

}

Window::Window()
{
    setWindowTitle("Morphing");

    auto *canvas = new MorphView(this);
    auto *morph = new QSlider(Qt::Horizontal, this);
    morph->setRange(0, 100);
    connect(morph, &QSlider::valueChanged, canvas, [canvas](int value) {
        canvas->morph = float(value) / 100.0f;
    });

    auto *settings = new QFormLayout;
    settings->addRow("Morph", morph);
    const auto floatControl = [this, canvas, settings](const QString &label, float &value,
                                                        double min, double max, double step) {
        auto *control = new QDoubleSpinBox(this);
        control->setRange(min, max);
        control->setDecimals(step < 0.1 ? 2 : (step < 1.0 ? 1 : 0));
        control->setSingleStep(step);
        control->setValue(value);
        settings->addRow(label, control);
        connect(control, &QDoubleSpinBox::valueChanged, canvas, [&value](double changed) {
            value = float(changed);
        });
    };
    floatControl("Directional", canvas->directional, 0.0, 3.0, 0.1);
    floatControl("Spot", canvas->spot, 0.0, 3.0, 0.1);
    floatControl("Spot cone", canvas->cone, 5.0, 65.0, 1.0);

    const auto intControl = [this, canvas, settings](const QString &label, int &value, int min, int max) {
        auto *control = new QSpinBox(this);
        control->setRange(min, max);
        control->setValue(value);
        settings->addRow(label, control);
        connect(control, &QSpinBox::valueChanged, canvas, [&value](int changed) {
            value = changed;
        });
    };
    intControl("AO samples", canvas->ssao.samples, 4, 64);
    intControl("Blur radius", canvas->ssao.blurRadius, 0, 4);
    floatControl("Depth tolerance", canvas->ssao.depthTolerance, 0.02, 0.60, 0.02);
    auto *preview = new QCheckBox("Show SSAO buffer", this);
    settings->addRow(preview);
    connect(preview, &QCheckBox::toggled, canvas, [canvas](bool checked) {
        canvas->ssao.preview = checked;
    });

    auto *fps = new QLabel("FPS: 0", this);
    settings->addRow(fps);
    connect(canvas, &OpenGLWidget::fpsUpdated, fps, [fps](double value) {
        fps->setText(QStringLiteral("FPS: %1").arg(value, 0, 'f', 0));
    });

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(canvas, 1);
    layout->addLayout(settings);
}
