#include "trayicon.h"

#include "engine.h"

#include <KStatusNotifierItem>

#include <QAction>
#include <QMenu>

TrayIcon::TrayIcon(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    m_sni = new KStatusNotifierItem(this);
    m_sni->setCategory(KStatusNotifierItem::ApplicationStatus);
    m_sni->setStatus(KStatusNotifierItem::Active);
    m_sni->setIconByName(QStringLiteral("chronometer"));
    m_sni->setTitle(QStringLiteral("Tempus"));

    // Not deleted explicitly: lives for the whole process.
    auto *menu = new QMenu();
    m_pauseAction = menu->addAction(QStringLiteral("Pause Tracking"));
    m_pauseAction->setCheckable(true);
    connect(m_pauseAction, &QAction::toggled, m_engine, [this](bool paused) {
        m_engine->setTrackingEnabled(!paused);
    });
    m_sni->setContextMenu(menu);

    connect(m_engine, &Engine::trackingEnabledChanged, this, [this] {
        m_pauseAction->setChecked(!m_engine->trackingEnabled());
        refresh();
    });
    connect(m_engine, &Engine::currentChanged, this, &TrayIcon::refresh);
    connect(m_engine, &Engine::idleChanged, this, &TrayIcon::refresh);
    connect(m_engine, &Engine::statsChanged, this, &TrayIcon::refresh);
    refresh();
}

void TrayIcon::setWindow(QWindow *window)
{
    m_sni->setAssociatedWindow(window);
}

void TrayIcon::refresh()
{
    QString text;
    if (!m_engine->trackingEnabled()) {
        text = QStringLiteral("Tracking paused");
        m_sni->setOverlayIconByName(QStringLiteral("media-playback-pause"));
    } else {
        m_sni->setOverlayIconByName(QString());
        if (m_engine->isIdle()) {
            text = QStringLiteral("Idle — %1 today").arg(m_engine->todayText());
        } else if (!m_engine->currentApp().isEmpty()) {
            text = QStringLiteral("Tracking %1 — %2 today").arg(m_engine->currentApp(), m_engine->todayText());
        } else {
            text = QStringLiteral("%1 today").arg(m_engine->todayText());
        }
    }
    m_sni->setToolTip(QStringLiteral("chronometer"), QStringLiteral("Tempus"), text);
}
