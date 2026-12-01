#pragma once

#include <QElapsedTimer>
#include <QLineF>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVector>

// The car as carscreen's events socket describes it (carscreen libs/events/SPEC.md), turned
// into what the scene draws: where the car is, which way it points, how fast it goes. Fixes
// come once a second; between them the car is carried forward along its course and eased, so
// the view moves at the display's rate without jumping when a fix lands.
//
// Positions are metres from the first fix: x east, y north.
class Drive : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString mode READ mode CONSTANT)
    Q_PROPERTY(bool session READ session NOTIFY changed)
    Q_PROPERTY(bool night READ night NOTIFY changed)
    Q_PROPERTY(bool fix READ fix NOTIFY changed)
    Q_PROPERTY(double speed READ speed NOTIFY changed)  // km/h, -1 when unknown
    Q_PROPERTY(QString gear READ gear NOTIFY changed)
    Q_PROPERTY(int satellites READ satellites NOTIFY changed)
    // Braking, from how fast the speed drops (no brake signal reaches us), or standing still
    // in gear, as with a foot on the pedal at a light.
    Q_PROPERTY(bool braking READ braking NOTIFY changed)
    Q_PROPERTY(bool hasPose READ hasPose NOTIFY poseChanged)
    Q_PROPERTY(double x READ x NOTIFY poseChanged)
    Q_PROPERTY(double y READ y NOTIFY poseChanged)
    Q_PROPERTY(double heading READ heading NOTIFY poseChanged)  // degrees clockwise from north
    Q_PROPERTY(double zoom READ zoom NOTIFY poseChanged)        // 0 parked to 1 at 90 km/h

public:
    explicit Drive(QObject *parent = nullptr);

    void connectSocket(const QString &path);
    void startDemo();
    static QString defaultSocket();

    // One event, at `now` seconds on the drive's clock. Public for tests.
    void handleLine(const QByteArray &line, double now);
    void handle(const QJsonObject &event, double now);
    // Moves the drawn car towards where the car should be at `now`. Public for tests.
    void step(double now);
    // Starts the trail over from where the car is, as T does in gauges for the trip.
    Q_INVOKABLE void clearTrail();

    QString mode() const { return m_mode; }
    bool session() const { return m_session; }
    bool night() const { return m_night; }
    bool fix() const { return m_hasFix; }
    double speed() const;
    QString gear() const { return m_gear; }
    int satellites() const { return m_satellites; }
    bool braking() const { return m_braking; }
    bool hasPose() const { return m_hasPose; }
    double x() const { return m_x; }
    double y() const { return m_y; }
    double heading() const { return m_heading; }
    double zoom() const { return m_zoom; }
    // The fixes driven through, at least 1.5 m apart, oldest first.
    const QVector<QPointF> &trail() const { return m_trail; }

    static constexpr double MinHeadingKmh = 5.0;
    static constexpr int TrailMax = 4000;
    // Coasting slows a car by well under 1 m/s²; a light touch of the brake is about 1.5.
    static constexpr double BrakeOn = 1.5, BrakeOff = 0.8;

signals:
    void changed();
    void poseChanged();
    void trailChanged();

private:
    double now() const { return m_clock.nsecsElapsed() / 1e9; }
    QPointF toLocal(double lat, double lon);
    void demoTick();
    void speedSample(double kmh, double now);

    QString m_mode = "socket";
    QElapsedTimer m_clock;
    QTimer m_frame, m_retry, m_demo;
    QLocalSocket m_socket;
    QString m_path;
    QByteArray m_buffer;

    bool m_session = false, m_night = false;
    bool m_hasOrigin = false;
    double m_lat0 = 0, m_lon0 = 0, m_metresPerLon = 0;

    bool m_hasFix = false;
    QPointF m_fix;
    double m_fixMps = 0, m_fixCourse = 0, m_fixAt = 0;
    double m_carKmh = -1, m_carAt = -100;
    QString m_gear;
    int m_satellites = 0;
    bool m_braking = false;
    double m_lastKmh = -1, m_lastKmhAt = 0;

    bool m_hasPose = false;
    double m_x = 0, m_y = 0, m_heading = 0, m_zoom = 0, m_lastStep = -1;
    QVector<QPointF> m_trail;

    QVector<QPointF> m_demoPath;
    double m_demoStart = 0, m_demoPos = 0;
};
