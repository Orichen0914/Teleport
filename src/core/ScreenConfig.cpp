#include "core/ScreenConfig.h"

namespace teleport {

int ScreenConfig::addScreen(ScreenShape::Type type)
{
    if (!canAdd()) return -1;

    int index = count();
    QString name = QString("Screen %1").arg(m_nextId++);

    if (type == ScreenShape::Quad) {
        // Default quad centered in a 1920x1080 canvas
        double x = 100.0 + index * 200.0;
        double y = 100.0 + index * 100.0;
        m_screens.push_back(ScreenShape::createDefaultQuad(
            name, QRectF(x, y, 400, 300)));
    } else {
        m_screens.push_back(ScreenShape::createDefaultPolygon(name));
    }

    return index;
}

void ScreenConfig::removeScreen(int index)
{
    if (index < 0 || index >= count()) return;
    m_screens.erase(m_screens.begin() + index);
}

void ScreenConfig::clear()
{
    m_screens.clear();
    m_nextId = 1;
}

} // namespace teleport
