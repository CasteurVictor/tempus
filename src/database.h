#pragma once

#include <QList>
#include <QObject>
#include <QSqlDatabase>
#include <QString>

class Database : public QObject
{
    Q_OBJECT
public:
    struct AppTotal {
        QString appId;
        QString category;
        qint64 seconds = 0;
    };

    explicit Database(QObject *parent = nullptr);

    bool open();

    // Returns the row id of the new interval; end is initialized to start.
    qint64 beginInterval(const QString &appId, const QString &title, qint64 start);
    void updateIntervalEnd(qint64 id, qint64 end);
    void deleteInterval(qint64 id);

    // Per-app totals within [from, to), clipped to the range, sorted descending.
    QList<AppTotal> appTotals(qint64 from, qint64 to) const;
    // Same range, grouped by category; appId is empty in the result.
    QList<AppTotal> categoryTotals(qint64 from, qint64 to) const;
    qint64 totalSeconds(qint64 from, qint64 to) const;

    // Empty category removes the mapping.
    void setCategory(const QString &appId, const QString &category);
    QStringList categories() const;

private:
    QSqlDatabase m_db;
};
