#include "gltfmesh.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

GltfAccessor accessor(const QJsonObject &root, int id, const QString &type,
                      int componentType, int elementSize, qsizetype dataSize)
{
    const auto entry = root.value("accessors").toArray().at(id).toObject();
    const auto view = root.value("bufferViews").toArray()
                          .at(entry.value("bufferView").toInt(-1)).toObject();
    if (entry.value("type").toString() != type ||
        entry.value("componentType").toInt() != componentType ||
        entry.contains("sparse") || view.value("buffer").toInt(-1) != 0)
        return {};

    const int count = entry.value("count").toInt();
    const int stride = view.value("byteStride").toInt(elementSize);
    const int viewOffset = view.value("byteOffset").toInt();
    const int viewSize = view.value("byteLength").toInt();
    const int elementOffset = entry.value("byteOffset").toInt();

    if (count < 1 || stride < elementSize || viewOffset < 0 || elementOffset < 0 ||
        qint64(viewOffset) + viewSize > dataSize ||
        qint64(elementOffset) + qint64(count - 1) * stride + elementSize > viewSize)
        return {};

    return {viewOffset + elementOffset, stride, count};
}

}

std::optional<GltfMesh> loadGltfMesh(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return std::nullopt;

    const auto root = QJsonDocument::fromJson(file.readAll()).object();
    const auto buffer = root.value("buffers").toArray().at(0).toObject();
    const auto uri = buffer.value("uri").toString();
    const auto prefix = QStringLiteral("data:application/octet-stream;base64,");
    const auto mesh = root.value("meshes").toArray().at(0).toObject();
    const auto primitive = mesh.value("primitives").toArray().at(0).toObject();
    if (!uri.startsWith(prefix) || primitive.value("mode").toInt(4) != 4)
        return std::nullopt;

    GltfMesh result;
    result.data = QByteArray::fromBase64(uri.mid(prefix.size()).toLatin1(),
                                         QByteArray::AbortOnBase64DecodingErrors);
    if (result.data.isEmpty() || result.data.size() != buffer.value("byteLength").toInt())
        return std::nullopt;

    const auto attributes = primitive.value("attributes").toObject();
    result.positions = accessor(root, attributes.value("POSITION").toInt(-1),
                                "VEC3", 5126, 12, result.data.size());
    result.normals = accessor(root, attributes.value("NORMAL").toInt(-1),
                              "VEC3", 5126, 12, result.data.size());
    result.indices = accessor(root, primitive.value("indices").toInt(-1),
                              "SCALAR", 5123, 2, result.data.size());

    if (result.positions.count == 0 || result.positions.count != result.normals.count ||
        result.indices.count == 0 || result.indices.count % 3 != 0 || result.indices.stride != 2)
        return std::nullopt;

    return result;
}
