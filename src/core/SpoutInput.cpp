#include "core/SpoutInput.h"
#include <SpoutReceiver.h>
#include <QDebug>

namespace teleport {

SpoutInput::SpoutInput() = default;

SpoutInput::~SpoutInput()
{
    shutdown();
}

bool SpoutInput::initialize()
{
    if (m_initialized) return true;

    m_receiver = new SpoutReceiver();
    m_receiver->SetReceiverName(nullptr); // Connect to active sender

    // Create GL texture with initial allocation
    glGenTextures(1, &m_texId);
    glBindTexture(GL_TEXTURE_2D, m_texId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D, 0);

    m_width = 1920;
    m_height = 1080;
    m_initialized = true;
    qDebug() << "SpoutInput initialized, texture ID:" << m_texId;
    return true;
}

void SpoutInput::shutdown()
{
    if (!m_initialized) return;

    if (m_receiver) {
        m_receiver->ReleaseReceiver();
        delete m_receiver;
        m_receiver = nullptr;
    }

    if (m_texId) {
        glDeleteTextures(1, &m_texId);
        m_texId = 0;
    }

    m_width = 0;
    m_height = 0;
    m_initialized = false;
}

bool SpoutInput::receiveFrame()
{
    if (!m_initialized || !m_receiver) return false;

    // Receive into our texture - Spout copies the sender's texture into ours
    bool result = m_receiver->ReceiveTexture(m_texId, GL_TEXTURE_2D);

    if (m_receiver->IsUpdated()) {
        // Sender dimensions changed - reallocate our texture
        unsigned int newW = m_receiver->GetSenderWidth();
        unsigned int newH = m_receiver->GetSenderHeight();

        if (newW != m_width || newH != m_height) {
            m_width = newW;
            m_height = newH;

            glBindTexture(GL_TEXTURE_2D, m_texId);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_width, m_height, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            glBindTexture(GL_TEXTURE_2D, 0);

            qDebug() << "Spout texture resized:" << senderName()
                     << m_width << "x" << m_height;
        }
    }

    return result;
}

bool SpoutInput::isConnected() const
{
    return m_receiver && m_receiver->IsConnected();
}

QString SpoutInput::senderName() const
{
    if (!m_receiver) return {};
    return QString::fromUtf8(m_receiver->GetSenderName());
}

void SpoutInput::selectSender(const QString& name)
{
    if (!m_receiver) return;
    if (name.isEmpty()) {
        m_receiver->SetReceiverName(nullptr);
    } else {
        m_receiver->SetReceiverName(name.toUtf8().constData());
    }
}

QStringList SpoutInput::availableSenders() const
{
    QStringList result;
    if (!m_receiver) return result;

    auto senders = m_receiver->GetSenderList();
    for (const auto& s : senders) {
        result.append(QString::fromStdString(s));
    }
    return result;
}

} // namespace teleport
