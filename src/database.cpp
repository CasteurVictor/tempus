#include "database.h"

#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>

Database::Database(QObject *parent)
    : QObject(parent)
{
}

bool Database::open()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);

    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
    m_db.setDatabaseName(dir + QStringLiteral("/tempus.db"));
    if (!m_db.open()) {
        qWarning("Failed to open database: %s", qPrintable(m_db.lastError().text()));
        return false;
    }

    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS intervals ("
                               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                               "app_id TEXT NOT NULL,"
                               "title TEXT NOT NULL DEFAULT '',"
                               "start_ts INTEGER NOT NULL,"
                               "end_ts INTEGER NOT NULL)"))) {
        qWarning("Failed to create table: %s", qPrintable(q.lastError().text()));
        return false;
    }
    q.exec(QStringLiteral("CREATE INDEX IF NOT EXISTS idx_intervals_start ON intervals(start_ts)"));
    return true;
}

qint64 Database::beginInterval(const QString &appId, const QString &title, qint64 start)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO intervals (app_id, title, start_ts, end_ts) VALUES (?, ?, ?, ?)"));
    q.addBindValue(appId);
    q.addBindValue(title);
    q.addBindValue(start);
    q.addBindValue(start);
    if (!q.exec()) {
        qWarning("Failed to insert interval: %s", qPrintable(q.lastError().text()));
        return -1;
    }
    return q.lastInsertId().toLongLong();
}

void Database::updateIntervalEnd(qint64 id, qint64 end)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE intervals SET end_ts = ? WHERE id = ?"));
    q.addBindValue(end);
    q.addBindValue(id);
    q.exec();
}

void Database::deleteInterval(qint64 id)
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM intervals WHERE id = ?"));
    q.addBindValue(id);
    q.exec();
}

QList<Database::AppTotal> Database::appTotals(qint64 from, qint64 to) const
{
    QList<AppTotal> result;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT app_id, SUM(MIN(end_ts, ?) - MAX(start_ts, ?)) AS secs "
                             "FROM intervals WHERE end_ts > ? AND start_ts < ? "
                             "GROUP BY app_id HAVING secs > 0 ORDER BY secs DESC"));
    q.addBindValue(to);
    q.addBindValue(from);
    q.addBindValue(from);
    q.addBindValue(to);
    if (q.exec()) {
        while (q.next()) {
            result.append({q.value(0).toString(), q.value(1).toLongLong()});
        }
    }
    return result;
}

qint64 Database::totalSeconds(qint64 from, qint64 to) const
{
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT SUM(MIN(end_ts, ?) - MAX(start_ts, ?)) "
                             "FROM intervals WHERE end_ts > ? AND start_ts < ?"));
    q.addBindValue(to);
    q.addBindValue(from);
    q.addBindValue(from);
    q.addBindValue(to);
    if (q.exec() && q.next()) {
        return q.value(0).toLongLong();
    }
    return 0;
}
