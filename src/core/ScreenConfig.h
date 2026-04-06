#pragma once

#include "core/Types.h"
#include <vector>

namespace teleport {

class ScreenConfig {
public:
    static constexpr int MaxScreens = 10;

    int addScreen(ScreenShape::Type type);
    void removeScreen(int index);
    void clear();

    int count() const { return static_cast<int>(m_screens.size()); }
    bool canAdd() const { return count() < MaxScreens; }

    ScreenShape& screen(int index) { return m_screens[index]; }
    const ScreenShape& screen(int index) const { return m_screens[index]; }

    std::vector<ScreenShape>& screens() { return m_screens; }
    const std::vector<ScreenShape>& screens() const { return m_screens; }

private:
    std::vector<ScreenShape> m_screens;
    int m_nextId = 1;
};

} // namespace teleport
