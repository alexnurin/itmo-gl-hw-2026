#pragma once

#include <QMatrix4x4>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QSize>

#include <memory>

class Ssao : protected QOpenGLExtraFunctions
{
public:
    bool initialize();
    bool bindScene(const QSize &size);
    void present(GLuint target, const QMatrix4x4 &projection);
    void release();

    int samples = 40;
    int blurRadius = 3;
    float depthTolerance = 0.16f;
    bool preview = false;

private:
    bool resizeTargets(const QSize &size);
    GLuint makeTexture(GLint internalFormat, GLenum format, GLenum type);
    void bindTexture(int unit, GLuint texture);
    void releaseTargets();

    QSize size_;
    GLuint sceneFbo_ = 0;
    GLuint occlusionFbo_ = 0;
    GLuint color_ = 0;
    GLuint normals_ = 0;
    GLuint depth_ = 0;
    GLuint occlusion_ = 0;
    QOpenGLVertexArrayObject vao_;
    std::unique_ptr<QOpenGLShaderProgram> calculate_;
    std::unique_ptr<QOpenGLShaderProgram> combine_;
};
