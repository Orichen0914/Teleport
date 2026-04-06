#pragma once

#include <QOpenGLShaderProgram>
#include <QMatrix4x4>
#include <QString>
#include <memory>

namespace teleport {

class ShaderProgram {
public:
    bool loadFromResources(const QString& vertPath, const QString& fragPath);

    void bind() { if (m_program) m_program->bind(); }
    void release() { if (m_program) m_program->release(); }

    void setUniform(const char* name, int value);
    void setUniform(const char* name, float value);
    void setUniform(const char* name, const QVector4D& value);
    void setUniform(const char* name, const QMatrix4x4& value);

    QOpenGLShaderProgram* program() { return m_program.get(); }

private:
    std::unique_ptr<QOpenGLShaderProgram> m_program;
};

} // namespace teleport
