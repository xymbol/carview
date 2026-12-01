#pragma once

#include <QObject>
#include <QString>

// km/h or mph. Neither the car nor carscreen says which the driver uses, so it is a setting,
// kept in a file like cartop's and gauges'. km/h unless mph was picked.
class Units : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool imperial READ imperial NOTIFY changed)
    Q_PROPERTY(QString speedLabel READ speedLabel NOTIFY changed)

public:
    explicit Units(const QString &file = {}, QObject *parent = nullptr);

    bool imperial() const { return m_imperial; }
    QString speedLabel() const { return m_imperial ? QStringLiteral("mph") : QStringLiteral("km/h"); }
    Q_INVOKABLE double speed(double kmh) const { return m_imperial ? kmh / 1.609344 : kmh; }
    Q_INVOKABLE void toggle();

signals:
    void changed();

private:
    QString m_file;
    bool m_imperial = false;
};
