// carview: the car seen from behind, heading-up, on the car screen, from carscreen's events.

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSurfaceFormat>
#include <QUrl>
#include <QtQuick3D/qquick3d.h>

#include "drive.h"
#include "theme.h"
#include "trail.h"
#include "translator.h"
#include "units.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    // Multisampling for the 3D view; it needs the application, and must come before the first
    // window.
    QSurfaceFormat::setDefaultFormat(QQuick3D::idealSurfaceFormat(4));
    app.setApplicationName("carview");
    app.setApplicationVersion("0.1.0");
    // Matches the window to carview.desktop, so the compositor and the launcher pick up its icon.
    app.setDesktopFileName("carview");
    app.setWindowIcon(QIcon::fromTheme("carview"));

    QCommandLineParser parser;
    parser.setApplicationDescription("The car seen from behind, heading-up, from carscreen's events socket.");
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption socket("socket", "carscreen's events socket.", "path", Drive::defaultSocket());
    QCommandLineOption demo("demo", "Play a made-up drive, no car needed.");
    QCommandLineOption fullscreen("fullscreen", "Start full screen.");
    parser.addOptions({socket, demo, fullscreen});
    parser.process(app);

    QQuickStyle::setStyle("Material");
    Translator translator;
    app.installTranslator(&translator);
    Theme theme;
    Units units;
    Drive drive;
    if (parser.isSet(demo))
        drive.startDemo();
    else
        drive.connectSocket(parser.value(socket));

    qmlRegisterType<TrailGeometry>("Carview", 1, 0, "TrailGeometry");
    qmlRegisterUncreatableType<Drive>("Carview", 1, 0, "Drive", "The drive comes from C++.");

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("drive", &drive);
    engine.rootContext()->setContextProperty("units", &units);
    engine.rootContext()->setContextProperty("startFullScreen", parser.isSet(fullscreen));
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    return app.exec();
}
