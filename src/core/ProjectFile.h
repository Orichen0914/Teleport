#pragma once

#include "core/Types.h"
#include <QString>

namespace teleport {

class ProjectFile {
public:
    static bool save(const QString& filePath, const ProjectData& data);
    static bool load(const QString& filePath, ProjectData& data);
};

} // namespace teleport
