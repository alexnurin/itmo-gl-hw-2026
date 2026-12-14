#include "ssao.h"

namespace {

std::unique_ptr<QOpenGLShaderProgram> screenProgram(const char *fragment)
{
    auto program = std::make_unique<QOpenGLShaderProgram>();
    if (program->addShaderFromSourceFile(QOpenGLShader::Vertex, ":/shaders/screen.vs") &&
        program->addShaderFromSourceFile(QOpenGLShader::Fragment, fragment) &&
        program->link())
        return program;

    qCritical("Could not link screen shaders: %s", qPrintable(program->log()));
    return {};
}

}

bool Ssao::initialize()
{
    initializeOpenGLFunctions();
    calculate_ = screenProgram(":/shaders/ssao.fs");
    combine_ = screenProgram(":/shaders/compose.fs");
    return calculate_ && combine_ && vao_.create();
}

GLuint Ssao::makeTexture(GLint internalFormat, GLenum format, GLenum type)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, size_.width(), size_.height(), 0,
                 format, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return texture;
}

bool Ssao::resizeTargets(const QSize &size)
{
    releaseTargets();
    size_ = size;
    if (size_.isEmpty())
        return false;

    color_ = makeTexture(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
    normals_ = makeTexture(GL_RGBA16F, GL_RGBA, GL_FLOAT);
    depth_ = makeTexture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT);
    occlusion_ = makeTexture(GL_R8, GL_RED, GL_UNSIGNED_BYTE);

    const GLenum sceneBuffers[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glGenFramebuffers(1, &sceneFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, normals_, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth_, 0);
    glDrawBuffers(2, sceneBuffers);
    const bool sceneComplete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    glGenFramebuffers(1, &occlusionFbo_);
    glBindFramebuffer(GL_FRAMEBUFFER, occlusionFbo_);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, occlusion_, 0);
    glDrawBuffers(1, sceneBuffers);
    const bool occlusionComplete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    if (!sceneComplete || !occlusionComplete) {
        qCritical("Could not create SSAO framebuffers");
        releaseTargets();
        return false;
    }
    return true;
}

bool Ssao::bindScene(const QSize &size)
{
    if (size != size_ && !resizeTargets(size))
        return false;
    if (!sceneFbo_)
        return false;
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo_);
    glViewport(0, 0, size_.width(), size_.height());
    return true;
}

void Ssao::bindTexture(int unit, GLuint texture)
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
}

void Ssao::present(GLuint target, const QMatrix4x4 &projection)
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    const auto inverseProjection = projection.inverted();
    QOpenGLVertexArrayObject::Binder bind(&vao_);

    glBindFramebuffer(GL_FRAMEBUFFER, occlusionFbo_);
    bindTexture(0, depth_);
    bindTexture(1, normals_);
    calculate_->bind();
    calculate_->setUniformValue("depthMap", 0);
    calculate_->setUniformValue("normalMap", 1);
    calculate_->setUniformValue("projection", projection);
    calculate_->setUniformValue("inverseProjection", inverseProjection);
    calculate_->setUniformValue("sampleCount", samples);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindFramebuffer(GL_FRAMEBUFFER, target);
    bindTexture(2, occlusion_);
    bindTexture(3, color_);
    combine_->bind();
    combine_->setUniformValue("depthMap", 0);
    combine_->setUniformValue("normalMap", 1);
    combine_->setUniformValue("occlusionMap", 2);
    combine_->setUniformValue("sceneColor", 3);
    combine_->setUniformValue("inverseProjection", inverseProjection);
    combine_->setUniformValue("blurRadius", blurRadius);
    combine_->setUniformValue("depthTolerance", depthTolerance);
    combine_->setUniformValue("showOcclusion", int(preview));
    glDrawArrays(GL_TRIANGLES, 0, 3);
    combine_->release();
    glActiveTexture(GL_TEXTURE0);
}

void Ssao::releaseTargets()
{
    const GLuint textures[] = {color_, normals_, depth_, occlusion_};
    const GLuint framebuffers[] = {sceneFbo_, occlusionFbo_};
    glDeleteFramebuffers(2, framebuffers);
    glDeleteTextures(4, textures);
    sceneFbo_ = occlusionFbo_ = 0;
    color_ = normals_ = depth_ = occlusion_ = 0;
}

void Ssao::release()
{
    if (sceneFbo_)
        releaseTargets();
    size_ = {};
    vao_.destroy();
    combine_.reset();
    calculate_.reset();
}
