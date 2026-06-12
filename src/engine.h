#pragma once

#include <QObject>
#include <QString>
#include <QTimer>

class Database;

// Core tracking logic: turns window/idle events into stored intervals.
class Engine : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool trackingEnabled READ trackingEnabled WRITE setTrackingEnabled NOTIFY trackingEnabledChanged)
    Q_PROPERTY(bool idle READ isIdle NOTIFY idleChanged)
    Q_PROPERTY(QString currentApp READ currentApp NOTIFY currentChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentChanged)
    Q_PROPERTY(QString todayText READ todayText NOTIFY statsChanged)
    Q_PROPERTY(int idleMinutes READ idleMinutes WRITE setIdleMinutes NOTIFY idleMinutesChanged)
    Q_PROPERTY(bool autostart READ autostart WRITE setAutostart NOTIFY autostartChanged)
    Q_PROPERTY(QStringList categories READ categories NOTIFY categoriesChanged)
    Q_PROPERTY(bool startHidden READ startHidden CONSTANT)
public:
    explicit Engine(Database *db, QObject *parent = nullptr);

    bool trackingEnabled() const { return m_enabled; }
    void setTrackingEnabled(bool enabled);
    bool isIdle() const { return m_idle; }
    QString currentApp() const;
    QString currentTitle() const { return m_curTitle; }
    QString todayText() const;
    int idleMinutes() const { return m_idleMinutes; }
    void setIdleMinutes(int minutes);
    bool autostart() const;
    void setAutostart(bool enabled);
    QStringList categories() const;
    bool startHidden() const { return m_startHidden; }
    void setStartHidden(bool hidden) { m_startHidden = hidden; }

    Q_INVOKABLE void setCategory(const QString &appId, const QString &category);
    Q_INVOKABLE static QString formatDuration(qint64 seconds);
    static QString prettyAppName(const QString &appId);

public Q_SLOTS:
    void onActiveWindowChanged(const QString &appId, const QString &caption);
    void onIdleChanged(bool idle);
    void shutdown();

Q_SIGNALS:
    void trackingEnabledChanged();
    void idleChanged();
    void currentChanged();
    void statsChanged();
    void idleMinutesChanged();
    void autostartChanged();
    void categoriesChanged();

private:
    void closeCurrent(qint64 end);
    void openCurrent(qint64 start);

    Database *m_db;
    QTimer m_heartbeat;
    QString m_curAppId;
    QString m_curTitle;
    qint64 m_openId = -1;
    qint64 m_openStart = 0;
    bool m_enabled = true;
    bool m_idle = false;
    bool m_startHidden = false;
    int m_idleMinutes = 3;
};
