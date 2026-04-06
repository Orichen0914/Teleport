#include "core/ProjectFile.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

namespace teleport {

static QJsonObject pointToJson(const QPointF& p)
{
    QJsonObject obj;
    obj["x"] = p.x();
    obj["y"] = p.y();
    return obj;
}

static QPointF pointFromJson(const QJsonObject& obj)
{
    return QPointF(obj["x"].toDouble(), obj["y"].toDouble());
}

static QJsonObject rectToJson(const QRectF& r)
{
    QJsonObject obj;
    obj["x"] = r.x();
    obj["y"] = r.y();
    obj["w"] = r.width();
    obj["h"] = r.height();
    return obj;
}

static QRectF rectFromJson(const QJsonObject& obj)
{
    return QRectF(obj["x"].toDouble(), obj["y"].toDouble(),
                  obj["w"].toDouble(), obj["h"].toDouble());
}

bool ProjectFile::save(const QString& filePath, const ProjectData& data)
{
    QJsonObject root;
    root["version"] = data.version;
    root["name"] = data.name;

    QJsonObject output;
    output["width"] = data.outputWidth;
    output["height"] = data.outputHeight;
    root["output"] = output;

    root["spoutSender"] = data.spoutSenderName;

    QJsonArray screensArr;
    for (const auto& s : data.screens) {
        QJsonObject sObj;
        sObj["name"] = s.name;
        sObj["type"] = (s.type == ScreenShape::Quad) ? "quad" : "polygon";
        sObj["visible"] = s.visible;
        sObj["sourceRegion"] = rectToJson(s.sourceRegion);

        QJsonArray verts;
        for (const auto& v : s.vertices) {
            verts.append(pointToJson(v));
        }
        sObj["vertices"] = verts;
        screensArr.append(sObj);
    }
    root["screens"] = screensArr;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "Failed to open file for writing:" << filePath;
        return false;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

bool ProjectFile::load(const QString& filePath, ProjectData& data)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open file for reading:" << filePath;
        return false;
    }

    QJsonParseError err;
    auto doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error:" << err.errorString();
        return false;
    }

    auto root = doc.object();
    data.version = root["version"].toInt(1);
    data.name = root["name"].toString("Untitled");

    auto output = root["output"].toObject();
    data.outputWidth = output["width"].toInt(1920);
    data.outputHeight = output["height"].toInt(1080);

    data.spoutSenderName = root["spoutSender"].toString();

    data.screens.clear();
    auto screensArr = root["screens"].toArray();
    for (const auto& val : screensArr) {
        auto sObj = val.toObject();
        ScreenShape s;
        s.name = sObj["name"].toString();
        s.type = (sObj["type"].toString() == "quad") ? ScreenShape::Quad : ScreenShape::Polygon;
        s.visible = sObj["visible"].toBool(true);
        s.sourceRegion = rectFromJson(sObj["sourceRegion"].toObject());

        auto verts = sObj["vertices"].toArray();
        for (const auto& vVal : verts) {
            s.vertices.push_back(pointFromJson(vVal.toObject()));
        }
        data.screens.push_back(std::move(s));
    }

    return true;
}

} // namespace teleport
