#include "database.h"
#include "engine.h"
#include "idlemonitor.h"
#include "reportmodel.h"
#include "trayicon.h"
#include "windowwatcher.h"

#include <QApplication>
#include <QDBusConnection>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>

static const char *MODULE_URI = "io.github.marvi.tempus";

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("tempus"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("marvi.github.io"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Tempus"));
    QGuiApplication::setDesktopFileName(QStringLiteral("io.github.marvi.tempus"));
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("chronometer")));
    QApplication::setQuitOnLastWindowClosed(false);

    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    // Single instance, and the bus name the KWin script reports back to.
    if (!QDBusConnection::sessionBus().registerService(QStringLiteral("io.github.marvi.tempus"))) {
        qWarning("Tempus is already running.");
        return 0;
    }

    Database db;
    if (!db.open()) {
        return 1;
    }

    Engine engine(&db);
    engine.setStartHidden(app.arguments().contains(QStringLiteral("--hidden")));
    WindowWatcher watcher;
    QObject::connect(&watcher, &WindowWatcher::activeWindowChanged, &engine, &Engine::onActiveWindowChanged);

    IdleMonitor idleMonitor(engine.idleMinutes());
    QObject::connect(&idleMonitor, &IdleMonitor::idleChanged, &engine, &Engine::onIdleChanged);
    QObject::connect(&engine, &Engine::idleMinutesChanged, &idleMonitor, [&] {
        idleMonitor.setThresholdMinutes(engine.idleMinutes());
    });

    if (!watcher.start()) {
        qWarning("Window tracking could not be started; Tempus will record nothing.");
    }

    ReportModel todayModel(&db, &engine);
    todayModel.setRangeMode(0);
    ReportModel reportModel(&db, &engine);
    reportModel.setRangeMode(1);

    QQmlApplicationEngine qml;
    qmlRegisterSingletonInstance(MODULE_URI, 1, 0, "Engine", &engine);
    qmlRegisterSingletonInstance(MODULE_URI, 1, 0, "TodayModel", &todayModel);
    qmlRegisterSingletonInstance(MODULE_URI, 1, 0, "ReportModel", &reportModel);
    qml.load(QUrl(QStringLiteral("qrc:/qml/Main.qml")));
    if (qml.rootObjects().isEmpty()) {
        return 1;
    }

    TrayIcon tray(&engine);
    tray.setWindow(qobject_cast<QQuickWindow *>(qml.rootObjects().constFirst()));

    QObject::connect(&app, &QApplication::aboutToQuit, [&] {
        engine.shutdown();
        watcher.stop();
    });

    return app.exec();
}
