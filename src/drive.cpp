#include "drive.h"

#include <QJsonDocument>
#include <QtMath>

namespace {

constexpr double MetresPerLat = 111320.0;

double wrap180(double degrees) {
    return std::fmod(std::fmod(degrees, 360.0) + 540.0, 360.0) - 180.0;
}

// Fraction of the way to close in `dt` seconds with time constant `tau`.
double ease(double dt, double tau) {
    return 1.0 - std::exp(-dt / tau);
}

QString runtimeDir() {
    const QString dir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    return dir.isEmpty() ? QStringLiteral("/tmp") : dir;
}

}  // namespace

Drive::Drive(QObject *parent) : QObject(parent) {
    m_clock.start();
    // The view moves every frame; 60 Hz is the rate the scene renders at.
    m_frame.setInterval(16);
    connect(&m_frame, &QTimer::timeout, this, [this] { step(now()); });
    m_frame.start();

    m_retry.setInterval(2000);
    connect(&m_retry, &QTimer::timeout, this, [this] {
        if (m_socket.state() == QLocalSocket::UnconnectedState)
            m_socket.connectToServer(m_path);
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, [this] {
        m_buffer += m_socket.readAll();
        qsizetype end;
        while ((end = m_buffer.indexOf('\n')) >= 0) {
            handleLine(m_buffer.left(end), now());
            m_buffer.remove(0, end + 1);
        }
    });
    connect(&m_socket, &QLocalSocket::disconnected, this, [this] {
        m_buffer.clear();
        handle({{"event", "session"}, {"state", "stopped"}}, now());
    });
}

QString Drive::defaultSocket() {
    return runtimeDir() + "/carscreen/events.sock";
}

void Drive::connectSocket(const QString &path) {
    m_mode = "socket";
    m_path = path;
    m_socket.connectToServer(m_path);
    m_retry.start();
}

double Drive::speed() const {
    // The car's own sensor while it reports (carscreen sends 0 in park), GPS otherwise.
    if (m_carKmh >= 0 && now() - m_carAt < 3.0)
        return m_carKmh;
    return m_hasFix ? m_fixMps * 3.6 : -1;
}

QPointF Drive::toLocal(double lat, double lon) {
    if (!m_hasOrigin) {
        m_hasOrigin = true;
        m_lat0 = lat;
        m_lon0 = lon;
        m_metresPerLon = MetresPerLat * std::cos(qDegreesToRadians(lat));
    }
    return {(lon - m_lon0) * m_metresPerLon, (lat - m_lat0) * MetresPerLat};
}

void Drive::handleLine(const QByteArray &line, double now) {
    const auto document = QJsonDocument::fromJson(line);
    if (document.isObject())
        handle(document.object(), now);
}

void Drive::handle(const QJsonObject &e, double now) {
    const QString kind = e.value("event").toString();
    if (kind == "session") {
        m_session = e.value("state").toString() == "running";
        if (!m_session) {
            m_hasFix = false;
            m_carKmh = -1;
            m_gear.clear();
        }
        emit changed();
    } else if (kind == "night_mode") {
        m_night = e.value("on").toBool();
        emit changed();
    } else if (kind == "vehicle") {
        const auto kmh = e.value("speed_kmh");
        if (e.value("stale").toBool() || !kmh.isDouble()) {
            m_carKmh = -1;
        } else {
            m_carKmh = kmh.toDouble();
            m_carAt = now;
        }
        m_gear = e.value("gear").toString();
        if (m_carKmh >= 0)
            speedSample(m_carKmh, now);
        emit changed();
    } else if (kind == "location") {
        m_session = true;
        const auto lat = e.value("lat"), lon = e.value("lon");
        if (e.value("stale").toBool() || !e.value("fix").toBool() || !lat.isDouble() || !lon.isDouble()) {
            m_hasFix = false;
            emit changed();
            return;
        }
        const double kmh = e.value("speed_kmh").toDouble(0);
        const auto course = e.value("course_deg");
        // Standing still, the GPS course wanders: keep the last one.
        if (course.isDouble() && kmh >= MinHeadingKmh)
            m_fixCourse = course.toDouble();
        else if (!m_hasFix && !m_hasPose && course.isDouble())
            m_fixCourse = course.toDouble();
        m_fix = toLocal(lat.toDouble(), lon.toDouble());
        m_fixMps = kmh / 3.6;
        m_fixAt = now;
        m_hasFix = true;
        m_satellites = e.value("sats").toInt();
        // GPS speed decides braking only while the car's own sensor is silent.
        if (now - m_carAt >= 3.0)
            speedSample(kmh, now);
        if (m_trail.isEmpty() || QLineF(m_trail.last(), m_fix).length() > 1.5) {
            m_trail.append(m_fix);
            if (m_trail.size() > TrailMax)
                m_trail.removeFirst();
            emit trailChanged();
        }
        emit changed();
    }
}

void Drive::clearTrail() {
    m_trail.clear();
    if (m_hasFix)
        m_trail.append(m_fix);
    emit trailChanged();
    emit poseChanged();
}

void Drive::speedSample(double kmh, double now) {
    const double dt = now - m_lastKmhAt;
    bool braking = m_braking;
    if (m_lastKmh >= 0 && dt > 0.2 && dt < 3.0) {
        const double decel = (m_lastKmh - kmh) / 3.6 / dt;
        if (decel >= BrakeOn)
            braking = true;
        else if (decel < BrakeOff)
            braking = false;
    }
    // Stopped in gear: the foot is on the brake. Parked: it is not.
    if (kmh < 1.0)
        braking = m_gear != "P" && m_gear != "N" && !m_gear.isEmpty();
    m_lastKmh = kmh;
    m_lastKmhAt = now;
    if (braking != m_braking) {
        m_braking = braking;
        emit changed();
    }
}

void Drive::step(double now) {
    const double dt = m_lastStep < 0 ? 0 : std::clamp(now - m_lastStep, 0.0, 0.1);
    m_lastStep = now;
    if (!m_hasFix)
        return;
    const double ahead = std::min(2.0, now - m_fixAt) * m_fixMps;
    const double course = qDegreesToRadians(m_fixCourse);
    const double tx = m_fix.x() + ahead * std::sin(course);
    const double ty = m_fix.y() + ahead * std::cos(course);
    if (!m_hasPose) {
        m_hasPose = true;
        m_x = tx;
        m_y = ty;
        m_heading = m_fixCourse;
    } else {
        const double k = ease(dt, 0.25);
        m_x += (tx - m_x) * k;
        m_y += (ty - m_y) * k;
        m_heading = std::fmod(m_heading + wrap180(m_fixCourse - m_heading) * ease(dt, 0.4) + 360.0, 360.0);
    }
    const double target = std::min(1.0, std::max(0.0, speed()) / 90.0);
    m_zoom += (target - m_zoom) * ease(dt, 1.5);
    emit poseChanged();
}

// A drive around a 400 m by 250 m block with rounded corners, speeding up, braking to a stop
// every 40 s, and turning to night after a minute.
void Drive::startDemo() {
    m_mode = "demo";
    const double w = 400, h = 250, r = 30, step = 2;
    const struct { double cx, cy, a0; } corners[] = {{w - r, r, -90}, {w - r, h - r, 0}, {r, h - r, 90}, {r, r, 180}};
    auto straight = [&](QPointF to) {
        const QPointF from = m_demoPath.last();
        const int n = int(QLineF(from, to).length() / step);
        for (int i = 1; i < n; ++i)
            m_demoPath.append(from + (to - from) * (double(i) / n));
    };
    for (const auto &c : corners) {
        const QPointF start(c.cx + r * std::cos(qDegreesToRadians(c.a0)), c.cy + r * std::sin(qDegreesToRadians(c.a0)));
        if (!m_demoPath.isEmpty())
            straight(start);
        for (int d = 0; d <= 90; d += 6)
            m_demoPath.append({c.cx + r * std::cos(qDegreesToRadians(c.a0 + d)), c.cy + r * std::sin(qDegreesToRadians(c.a0 + d))});
    }
    straight(m_demoPath.first());
    m_demoStart = now();
    handle({{"event", "session"}, {"state", "running"}}, now());
    handle({{"event", "night_mode"}, {"on", false}}, now());
    m_demo.setInterval(1000);
    connect(&m_demo, &QTimer::timeout, this, &Drive::demoTick);
    m_demo.start();
    demoTick();
}

void Drive::demoTick() {
    const double t = now();
    const double elapsed = t - m_demoStart;
    const double phase = std::fmod(elapsed, 40.0);
    // Speed up for 8 s, cruise, brake to a stop over 4 s from 30 s, and wait in gear.
    const double cruise = 50.0 * (1 - 0.3 * std::pow(std::sin(elapsed / 5), 2));
    const double kmh = phase < 8 ? cruise * phase / 8 : phase < 30 ? cruise : phase < 34 ? cruise * (34 - phase) / 4 : 0;
    const int total = m_demoPath.size();
    m_demoPos = std::fmod(m_demoPos + kmh / 3.6 / 2.0, total);
    const QPointF p = m_demoPath[int(m_demoPos)], next = m_demoPath[(int(m_demoPos) + 1) % total];
    const double course = std::fmod(qRadiansToDegrees(std::atan2(next.x() - p.x(), next.y() - p.y())) + 360, 360);
    if (!m_night && elapsed > 60)
        handle({{"event", "night_mode"}, {"on", true}}, t);
    const double lat0 = -34.6037, lon0 = -58.3816;
    const double mLon = MetresPerLat * std::cos(qDegreesToRadians(lat0));
    handle({{"event", "location"}, {"fix", true}, {"lat", lat0 + p.y() / MetresPerLat}, {"lon", lon0 + p.x() / mLon},
            {"speed_kmh", kmh}, {"course_deg", course}, {"sats", 9}}, t);
    handle({{"event", "vehicle"}, {"speed_kmh", kmh}, {"gear", "D"}}, t);
}
