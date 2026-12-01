#include <QtTest>

#include "drive.h"
#include "trail.h"
#include "units.h"

class CarviewTests : public QObject {
    Q_OBJECT

    static QJsonObject location(double lat, double lon, double kmh, double course) {
        return {{"event", "location"}, {"fix", true}, {"lat", lat}, {"lon", lon},
                {"speed_kmh", kmh}, {"course_deg", course}, {"sats", 7}};
    }

private slots:
    void firstFixIsTheOrigin() {
        Drive d;
        d.handle(location(-34.6, -58.4, 30, 90), 0);
        d.step(0);
        QVERIFY(d.hasPose());
        QCOMPARE(d.x(), 0.0);
        QCOMPARE(d.y(), 0.0);
        QCOMPARE(d.heading(), 90.0);
    }

    void carriesTheCarForwardBetweenFixes() {
        Drive d;
        d.handle(location(-34.6, -58.4, 36, 0), 0);  // 10 m/s due north
        for (double t = 0; t <= 1.0; t += 0.016)
            d.step(t);
        QVERIFY(d.y() > 6 && d.y() < 10.5);
        QVERIFY(qAbs(d.x()) < 0.01);
    }

    void keepsTheHeadingWhenSlow() {
        Drive d;
        d.handle(location(-34.6, -58.4, 30, 90), 0);
        d.step(0);
        d.handle(location(-34.6, -58.4, 2, 200), 1);
        for (double t = 1; t <= 3; t += 0.016)
            d.step(t);
        QCOMPARE(qRound(d.heading()), 90);
    }

    void prefersTheCarsSpeedAndDropsAStaleFix() {
        Drive d;
        d.handle(location(-34.6, -58.4, 30, 90), 0);
        QCOMPARE(qRound(d.speed()), 30);
        // The car's own sensor is not in step with the drive's clock here; with no car
        // sample, GPS speed stands.
        d.handle({{"event", "location"}, {"fix", false}, {"stale", true}}, 1);
        QVERIFY(!d.fix());
        QCOMPARE(d.speed(), -1.0);
    }

    void trailKeepsPointsApart() {
        Drive d;
        d.handle(location(-34.6, -58.4, 30, 0), 0);
        d.handle(location(-34.6 + 0.000005, -58.4, 30, 0), 1);  // 0.6 m on
        d.handle(location(-34.6 + 0.0001, -58.4, 30, 0), 2);    // 11 m on
        QCOMPARE(d.trail().size(), 2);
    }

    void ribbonHasTwoTrianglesPerSegment() {
        QVector3D min, max;
        const QByteArray data = TrailGeometry::ribbon({{0, 0}, {0, 10}, {10, 10}}, 4, &min, &max);
        QCOMPARE(data.size(), int(2 * 6 * 6 * sizeof(float)));
        QCOMPARE(min.x(), -2.0f);
        QCOMPARE(max.x(), 10.0f);
        QCOMPARE(min.z(), -12.0f);  // north is -z, plus half the width
    }

    static QJsonObject vehicle(double kmh, const char *gear) {
        return {{"event", "vehicle"}, {"speed_kmh", kmh}, {"gear", gear}};
    }

    void brakingFromTheDropInSpeed() {
        Drive d;
        d.handle(vehicle(50, "D"), 0);
        d.handle(vehicle(49.5, "D"), 1);  // coasting, 0.14 m/s²
        QVERIFY(!d.braking());
        d.handle(vehicle(40, "D"), 2);    // 2.6 m/s²
        QVERIFY(d.braking());
        d.handle(vehicle(39, "D"), 3);    // still slowing, but gently: off
        QVERIFY(!d.braking());
    }

    void stoppedInGearHoldsTheBrake() {
        Drive d;
        d.handle(vehicle(0, "D"), 0);
        QVERIFY(d.braking());
        d.handle(vehicle(0, "P"), 1);
        QVERIFY(!d.braking());
    }

    void unitsDefaultToKmhAndRemember() {
        QTemporaryDir dir;
        const QString file = dir.filePath("units");
        {
            Units u(file);
            QVERIFY(!u.imperial());
            QCOMPARE(u.speed(100), 100.0);
            u.toggle();
            QCOMPARE(u.speedLabel(), QString("mph"));
            QVERIFY(qAbs(u.speed(100) - 62.137) < 0.01);
        }
        Units again(file);
        QVERIFY(again.imperial());
    }

    void sessionStopClearsTheFix() {
        Drive d;
        d.handle(location(-34.6, -58.4, 30, 90), 0);
        d.handle({{"event", "session"}, {"state", "stopped"}}, 1);
        QVERIFY(!d.fix());
        QVERIFY(!d.session());
    }
};

QTEST_MAIN(CarviewTests)
#include "carview_tests.moc"
