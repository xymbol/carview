#include "trail.h"

#include <QVector3D>

namespace {
// Just above the ground, so the ribbon never flickers against it.
constexpr float Lift = 0.03f;
}

TrailGeometry::TrailGeometry(QQuick3DObject *parent) : QQuick3DGeometry(parent) {
    setPrimitiveType(PrimitiveType::Triangles);
    setStride(6 * sizeof(float));
    addAttribute(Attribute::PositionSemantic, 0, Attribute::F32Type);
    addAttribute(Attribute::NormalSemantic, 3 * sizeof(float), Attribute::F32Type);
}

void TrailGeometry::setDrive(Drive *drive) {
    if (m_drive == drive)
        return;
    if (m_drive)
        disconnect(m_drive, nullptr, this, nullptr);
    m_drive = drive;
    if (m_drive)
        connect(m_drive, &Drive::poseChanged, this, &TrailGeometry::rebuild);
    emit driveChanged();
    rebuild();
}

void TrailGeometry::setWidth(float width) {
    m_width = width;
    emit driveChanged();
    rebuild();
}

QByteArray TrailGeometry::ribbon(const QVector<QPointF> &points, float width, QVector3D *min, QVector3D *max) {
    QByteArray data;
    if (points.size() < 2)
        return data;
    data.reserve((points.size() - 1) * 6 * 6 * sizeof(float));
    *min = QVector3D(1e9f, Lift, 1e9f);
    *max = QVector3D(-1e9f, Lift, -1e9f);
    auto put = [&](float x, float z) {
        const float v[6] = {x, Lift, z, 0, 1, 0};
        data.append(reinterpret_cast<const char *>(v), sizeof v);
        *min = QVector3D(std::min(min->x(), x), Lift, std::min(min->z(), z));
        *max = QVector3D(std::max(max->x(), x), Lift, std::max(max->z(), z));
    };
    const float half = width / 2;
    for (int i = 1; i < points.size(); ++i) {
        const QPointF a = points[i - 1], b = points[i];
        const QPointF d = b - a;
        const double length = std::hypot(d.x(), d.y());
        if (length < 0.01)
            continue;
        // Left of the direction of travel, in metres east and north.
        const float nx = float(-d.y() / length) * half, ny = float(d.x() / length) * half;
        const float ax = float(a.x()), ay = float(a.y()), bx = float(b.x()), by = float(b.y());
        // North is -z. Counterclockwise seen from above, so the faces point up.
        put(ax - nx, -(ay - ny)); put(bx - nx, -(by - ny)); put(bx + nx, -(by + ny));
        put(ax - nx, -(ay - ny)); put(bx + nx, -(by + ny)); put(ax + nx, -(ay + ny));
    }
    return data;
}

void TrailGeometry::rebuild() {
    QVector<QPointF> points = m_drive ? m_drive->trail() : QVector<QPointF>{};
    if (m_drive && m_drive->hasPose())
        points.append({m_drive->x(), m_drive->y()});
    QVector3D min, max;
    const QByteArray data = ribbon(points, m_width, &min, &max);
    setVertexData(data);
    if (!data.isEmpty())
        setBounds(min, max);
    update();
}
