#include "render/ShaderProgram.h"
#include <QDebug>

namespace teleport {

bool ShaderProgram::loadFromResources(const QString& vertPath, const QString& fragPath)
{
    m_program = std::make_unique<QOpenGLShaderProgram>();

    if (!m_program->addShaderFromSourceFile(QOpenGLShader::Vertex, vertPath)) {
        qWarning() << "Vertex shader failed:" << m_program->log();
        return false;
    }

    if (!m_program->addShaderFromSourceFile(QOpenGLShader::Fragment, fragPath)) {
        qWarning() << "Fragment shader failed:" << m_program->log();
        return false;
    }

    if (!m_program->link()) {
        qWarning() << "Shader link failed:" << m_program->log();
        return false;
    }

    return true;
}

void ShaderProgram::setUniform(const char* name, int value)
{
    m_program->setUniformValue(name, value);
}

void ShaderProgram::setUniform(const char* name, float value)
{
    m_program->setUniformValue(name, value);
}

void ShaderProgram::setUniform(const char* name, const QVector4D& value)
{
    m_program->setUniformValue(name, value);
}

void ShaderProgram::setUniform(const char* name, const QMatrix4x4& value)
{
    m_program->setUniformValue(name, value);
}

} // namespace teleport
