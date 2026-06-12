#include "engine.h"

#include "database.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

static constexpr int HEARTBEAT_MS = 30 * 1000;

static QString autostartFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/autostart/io.github.marvi.tempus.desktop");
}

Engine::Engine(Database *db, QObject *parent)
    : QObject(parent)
    , m_db(db)
{
    KConfigGroup config(KSharedConfig::openConfig(), QStringLiteral("General"));
    m_idleMinutes = qBound(1, config.readEntry("idleMinutes", 3), 120);

    // Keep the open interval's end fresh so a crash loses at most one beat,
    // and give the UI a steady refresh signal.
    m_heartbeat.setInterval(HEARTBEAT_MS);
    connect(&m_heartbeat, &QTimer::timeout, this, [this] {
        if (m_openId >= 0) {
            m_db->updateIntervalEnd(m_openId, QDateTime::currentSecsSinceEpoch());
        }
        Q_EMIT statsChanged();
    });
    m_heartbeat.start();
}

QString Engine::currentApp() const
{
    return prettyAppName(m_curAppId);
}

QString Engine::todayText() const
{
    const qint64 from = QDate::currentDate().startOfDay().toSecsSinceEpoch();
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    return formatDuration(m_db->totalSeconds(from, now));
}

void Engine::setTrackingEnabled(bool enabled)
{
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (!enabled) {
        closeCurrent(now);
    } else if (!m_idle && !m_curAppId.isEmpty()) {
        openCurrent(now);
    }
    Q_EMIT trackingEnabledChanged();
    Q_EMIT statsChanged();
}

void Engine::setIdleMinutes(int minutes)
{
    minutes = qBound(1, minutes, 120);
    if (m_idleMinutes == minutes) {
        return;
    }
    m_idleMinutes = minutes;
    KConfigGroup config(KSharedConfig::openConfig(), QStringLiteral("General"));
    config.writeEntry("idleMinutes", minutes);
    config.sync();
    Q_EMIT idleMinutesChanged();
}

bool Engine::autostart() const
{
    return QFile::exists(autostartFilePath());
}

void Engine::setAutostart(bool enabled)
{
    if (enabled == autostart()) {
        return;
    }
    if (enabled) {
        const QString path = autostartFilePath();
        QDir().mkpath(path.left(path.lastIndexOf(QLatin1Char('/'))));
        QFile file(path);
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            const QString content = QStringLiteral(
                "[Desktop Entry]\n"
                "Type=Application\n"
                "Name=Tempus\n"
                "Comment=Automatic time tracking for KDE\n"
                "Exec=%1 --hidden\n"
                "Icon=chronometer\n"
                "Terminal=false\n").arg(QCoreApplication::applicationFilePath());
            file.write(content.toUtf8());
        }
    } else {
        QFile::remove(autostartFilePath());
    }
    Q_EMIT autostartChanged();
}

QStringList Engine::categories() const
{
    return m_db->categories();
}

void Engine::setCategory(const QString &appId, const QString &category)
{
    m_db->setCategory(appId, category.trimmed());
    Q_EMIT categoriesChanged();
    Q_EMIT statsChanged(); // models reload to pick up the new grouping
}

void Engine::onActiveWindowChanged(const QString &appId, const QString &caption)
{
    if (appId == m_curAppId && caption == m_curTitle) {
        return;
    }
    // Title-only changes (e.g. browser tabs, animated terminal titles) don't
    // split the interval; reports aggregate per app.
    if (appId == m_curAppId) {
        m_curTitle = caption;
        Q_EMIT currentChanged();
        return;
    }
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    m_curAppId = appId;
    m_curTitle = caption;
    closeCurrent(now);
    if (m_enabled && !m_idle && !appId.isEmpty()) {
        openCurrent(now);
    }
    Q_EMIT currentChanged();
    Q_EMIT statsChanged();
}

void Engine::onIdleChanged(bool idle)
{
    if (m_idle == idle) {
        return;
    }
    m_idle = idle;
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (idle) {
        // The user has already been idle for the threshold; don't count it.
        closeCurrent(now - qint64(m_idleMinutes) * 60);
    } else if (m_enabled && !m_curAppId.isEmpty()) {
        openCurrent(now);
    }
    Q_EMIT idleChanged();
    Q_EMIT statsChanged();
}

void Engine::shutdown()
{
    closeCurrent(QDateTime::currentSecsSinceEpoch());
}

void Engine::closeCurrent(qint64 end)
{
    if (m_openId < 0) {
        return;
    }
    end = qMax(end, m_openStart);
    if (end - m_openStart < 1) {
        m_db->deleteInterval(m_openId);
    } else {
        m_db->updateIntervalEnd(m_openId, end);
    }
    m_openId = -1;
}

void Engine::openCurrent(qint64 start)
{
    m_openId = m_db->beginInterval(m_curAppId, m_curTitle, start);
    m_openStart = start;
}

QString Engine::formatDuration(qint64 seconds)
{
    seconds = qMax<qint64>(0, seconds);
    const qint64 h = seconds / 3600;
    const qint64 m = (seconds % 3600) / 60;
    if (h > 0) {
        return QStringLiteral("%1h %2m").arg(h).arg(m);
    }
    if (m > 0) {
        return QStringLiteral("%1m").arg(m);
    }
    return QStringLiteral("%1s").arg(seconds);
}

QString Engine::prettyAppName(const QString &appId)
{
    QString name = appId;
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    if (dot >= 0) {
        name = name.mid(dot + 1);
    }
    if (!name.isEmpty()) {
        name[0] = name[0].toUpper();
    }
    return name;
}
