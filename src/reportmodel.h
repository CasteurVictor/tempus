#pragma once

#include <QAbstractListModel>
#include <QColor>
#include <QList>

class Database;
class Engine;

// Per-app time totals over a date range. rangeMode: 0 = today,
// 1 = last 7 days, 2 = last 30 days.
class ReportModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int rangeMode READ rangeMode WRITE setRangeMode NOTIFY rangeModeChanged)
    Q_PROPERTY(bool byCategory READ byCategory WRITE setByCategory NOTIFY byCategoryChanged)
    Q_PROPERTY(QString totalText READ totalText NOTIFY totalsChanged)
public:
    enum Roles {
        AppIdRole = Qt::UserRole + 1,
        NameRole,
        CategoryRole,
        SecondsRole,
        DurationRole,
        PercentRole,
        ColorRole,
    };

    explicit ReportModel(Database *db, Engine *engine, QObject *parent = nullptr);

    int rangeMode() const { return m_rangeMode; }
    void setRangeMode(int mode);
    bool byCategory() const { return m_byCategory; }
    void setByCategory(bool byCategory);
    QString totalText() const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

public Q_SLOTS:
    void reload();

Q_SIGNALS:
    void rangeModeChanged();
    void byCategoryChanged();
    void totalsChanged();

private:
    struct Row {
        QString appId;
        QString name;
        QString category;
        qint64 seconds = 0;
    };

    Database *m_db;
    QList<Row> m_rows;
    qint64 m_total = 0;
    int m_rangeMode = 0;
    bool m_byCategory = false;
};
