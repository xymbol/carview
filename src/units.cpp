#include "units.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

Units::Units(const QString &file, QObject *parent)
    : QObject(parent),
      m_file(file.isEmpty()
                 ? QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + "/carview/units"
                 : file) {
    QFile f(m_file);
    if (f.open(QIODevice::ReadOnly))
        m_imperial = f.readAll().trimmed() == "mph";
}

void Units::toggle() {
    m_imperial = !m_imperial;
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile f(m_file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(m_imperial ? "mph\n" : "kmh\n");
        f.commit();
    }
    emit changed();
}
