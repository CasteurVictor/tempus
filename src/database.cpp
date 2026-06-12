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
    if (!q.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS app_categories ("
                               "app_id TEXT PRIMARY KEY,"
                               "category TEXT NOT NULL)"))) {
        qWarning("Failed to create categories table: %s", qPrintable(q.lastError().text()));
        return false;
    }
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
    q.prepare(QStringLiteral("SELECT i.app_id, c.category, SUM(MIN(i.end_ts, ?) - MAX(i.start_ts, ?)) AS secs "
                             "FROM intervals i LEFT JOIN app_categories c ON c.app_id = i.app_id "
                             "WHERE i.end_ts > ? AND i.start_ts < ? "
                             "GROUP BY i.app_id HAVING secs > 0 ORDER BY secs DESC"));
    q.addBindValue(to);
    q.addBindValue(from);
    q.addBindValue(from);
    q.addBindValue(to);
    if (q.exec()) {
        while (q.next()) {
            result.append({q.value(0).toString(), q.value(1).toString(), q.value(2).toLongLong()});
        }
    }
    return result;
}

QList<Database::AppTotal> Database::categoryTotals(qint64 from, qint64 to) const
{
    QList<AppTotal> result;
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT COALESCE(c.category, 'Uncategorized') AS cat, "
                             "SUM(MIN(i.end_ts, ?) - MAX(i.start_ts, ?)) AS secs "
                             "FROM intervals i LEFT JOIN app_categories c ON c.app_id = i.app_id "
                             "WHERE i.end_ts > ? AND i.start_ts < ? "
                             "GROUP BY cat HAVING secs > 0 ORDER BY secs DESC"));
    q.addBindValue(to);
    q.addBindValue(from);
    q.addBindValue(from);
    q.addBindValue(to);
    if (q.exec()) {
        while (q.next()) {
            result.append({QString(), q.value(0).toString(), q.value(1).toLongLong()});
        }
    }
    return result;
}

void Database::setCategory(const QString &appId, const QString &category)
{
    QSqlQuery q(m_db);
    if (category.isEmpty()) {
        q.prepare(QStringLiteral("DELETE FROM app_categories WHERE app_id = ?"));
        q.addBindValue(appId);
    } else {
        q.prepare(QStringLiteral("INSERT INTO app_categories (app_id, category) VALUES (?, ?) "
                                 "ON CONFLICT(app_id) DO UPDATE SET category = excluded.category"));
        q.addBindValue(appId);
        q.addBindValue(category);
    }
    q.exec();
}

QStringList Database::categories() const
{
    QStringList result;
    QSqlQuery q(m_db);
    if (q.exec(QStringLiteral("SELECT DISTINCT category FROM app_categories ORDER BY category"))) {
        while (q.next()) {
            result.append(q.value(0).toString());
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
