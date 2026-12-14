#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

struct GltfAccessor
{
    int offset = 0;
    int stride = 0;
    int count = 0;
};

struct GltfMesh
{
    QByteArray data;
    GltfAccessor positions;
    GltfAccessor normals;
    GltfAccessor indices;
};

std::optional<GltfMesh> loadGltfMesh(const QString &path);
