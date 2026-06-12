#pragma once

#include <QObject>
#include <QString>
#include <qwindowdefs.h>

// Watches the active window. On Wayland this loads a KWin script that calls
// back over DBus (slot NotifyActiveWindow); on X11 it uses KWindowSystem.
class WindowWatcher : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.marvi.tempus.Tracker")
public:
    explicit WindowWatcher(QObject *parent = nullptr);

    bool start();
    void stop();

public Q_SLOTS:
    // Called by the KWin script over DBus.
    void NotifyActiveWindow(const QString &appId, const QString &caption);

Q_SIGNALS:
    void activeWindowChanged(const QString &appId, const QString &caption);

private:
    bool startWayland();
    bool startX11();
    void handleX11Window(WId id);

    bool m_scriptLoaded = false;
};
