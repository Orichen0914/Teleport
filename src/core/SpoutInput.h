#pragma once

#include <QString>
#include <QStringList>
#include <GL/gl.h>

// Forward declare to avoid pulling in all Spout headers
class SpoutReceiver;

namespace teleport {

class SpoutInput {
public:
    SpoutInput();
    ~SpoutInput();

    // Call after an OpenGL context is current
    bool initialize();
    void shutdown();

    // Call each frame - returns true if texture is valid
    bool receiveFrame();

    // Texture access
    GLuint textureId() const { return m_texId; }
    unsigned int width() const { return m_width; }
    unsigned int height() const { return m_height; }

    // Connection
    bool isConnected() const;
    QString senderName() const;
    void selectSender(const QString& name);
    QStringList availableSenders() const;

private:
    SpoutReceiver* m_receiver = nullptr;
    GLuint m_texId = 0;
    unsigned int m_width = 0;
    unsigned int m_height = 0;
    bool m_initialized = false;
};

} // namespace teleport
