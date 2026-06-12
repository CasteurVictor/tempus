#include "windowwatcher.h"

#include <KWindowInfo>
#include <KX11Extras>

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QStandardPaths>

static const QString KWIN_PLUGIN_NAME = QStringLiteral("tempus-tracker");

WindowWatcher::WindowWatcher(QObject *parent)
    : QObject(parent)
{
}

bool WindowWatcher::start()
{
    const QString platform = QGuiApplication::platformName();
    if (platform.startsWith(QStringLiteral("wayland"))) {
        return startWayland();
    }
    return startX11();
}

void WindowWatcher::stop()
{
    if (m_scriptLoaded) {
        QDBusInterface scripting(QStringLiteral("org.kde.KWin"), QStringLiteral("/Scripting"),
                                 QStringLiteral("org.kde.kwin.Scripting"));
        scripting.call(QStringLiteral("unloadScript"), KWIN_PLUGIN_NAME);
        m_scriptLoaded = false;
    }
}

void WindowWatcher::NotifyActiveWindow(const QString &appId, const QString &caption)
{
    Q_EMIT activeWindowChanged(appId, caption);
}

bool WindowWatcher::startWayland()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(QStringLiteral("/Tracker"), this, QDBusConnection::ExportAllSlots)) {
        qWarning("Failed to register /Tracker on the session bus");
        return false;
    }

    // KWin reads the script from disk, so extract it from our resources.
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    const QString scriptPath = dir + QStringLiteral("/tracker.js");
    QFile::remove(scriptPath);
    if (!QFile::copy(QStringLiteral(":/kwinscript/tracker.js"), scriptPath)) {
        qWarning("Failed to extract KWin script to %s", qPrintable(scriptPath));
        return false;
    }

    QDBusInterface scripting(QStringLiteral("org.kde.KWin"), QStringLiteral("/Scripting"),
                             QStringLiteral("org.kde.kwin.Scripting"), bus);
    scripting.call(QStringLiteral("unloadScript"), KWIN_PLUGIN_NAME);

    QDBusReply<int> reply = scripting.call(QStringLiteral("loadScript"), scriptPath, KWIN_PLUGIN_NAME);
    if (!reply.isValid() || reply.value() < 0) {
        qWarning("Failed to load KWin script: %s",
                 reply.isValid() ? "kwin rejected the script" : qPrintable(reply.error().message()));
        return false;
    }

    // Plasma 6 exposes the loaded script at /Scripting/ScriptN; older
    // versions used /N. Try both.
    const int id = reply.value();
    const QStringList paths = {
        QStringLiteral("/Scripting/Script%1").arg(id),
        QStringLiteral("/%1").arg(id),
    };
    for (const QString &path : paths) {
        QDBusInterface script(QStringLiteral("org.kde.KWin"), path, QStringLiteral("org.kde.kwin.Script"), bus);
        const QDBusMessage result = script.call(QStringLiteral("run"));
        if (result.type() != QDBusMessage::ErrorMessage) {
            m_scriptLoaded = true;
            return true;
        }
    }
    qWarning("Loaded KWin script but failed to run it");
    return false;
}

bool WindowWatcher::startX11()
{
    connect(KX11Extras::self(), &KX11Extras::activeWindowChanged, this, &WindowWatcher::handleX11Window);
    connect(KX11Extras::self(), &KX11Extras::windowChanged, this,
            [this](WId id, NET::Properties properties, NET::Properties2) {
                if (id == KX11Extras::activeWindow() && (properties & (NET::WMName | NET::WMVisibleName))) {
                    handleX11Window(id);
                }
            });
    handleX11Window(KX11Extras::activeWindow());
    return true;
}

void WindowWatcher::handleX11Window(WId id)
{
    if (!id) {
        Q_EMIT activeWindowChanged(QString(), QString());
        return;
    }
    KWindowInfo info(id, NET::WMName | NET::WMVisibleName, NET::WM2WindowClass);
    Q_EMIT activeWindowChanged(QString::fromUtf8(info.windowClassClass()).toLower(), info.name());
}
