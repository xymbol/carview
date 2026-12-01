#pragma once

#include <QQuick3DGeometry>

#include "drive.h"

// The road driven so far, as a flat ribbon on the ground: the drive's trail plus the car's
// drawn position, so it reaches the car. Scene units are metres, x east, -z north.
class TrailGeometry : public QQuick3DGeometry {
    Q_OBJECT
    Q_PROPERTY(Drive *drive READ drive WRITE setDrive NOTIFY driveChanged)
    Q_PROPERTY(float width READ width WRITE setWidth NOTIFY driveChanged)

public:
    explicit TrailGeometry(QQuick3DObject *parent = nullptr);

    Drive *drive() const { return m_drive; }
    void setDrive(Drive *drive);
    float width() const { return m_width; }
    void setWidth(float width);

    // Two triangles per segment, each vertex a position and an up normal. Public for tests.
    static QByteArray ribbon(const QVector<QPointF> &points, float width, QVector3D *min, QVector3D *max);

signals:
    void driveChanged();

private:
    void rebuild();

    Drive *m_drive = nullptr;
    float m_width = 4.0f;
};
