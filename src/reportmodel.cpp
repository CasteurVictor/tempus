#include "reportmodel.h"

#include "database.h"
#include "engine.h"

#include <QDateTime>

// Breeze-inspired palette, cycled per row.
static const QColor PALETTE[] = {
    QColor(0x3daee9), QColor(0xe74c3c), QColor(0x2ecc71), QColor(0xf39c12),
    QColor(0x9b59b6), QColor(0x1abc9c), QColor(0xfdbc4b), QColor(0xc0392b),
    QColor(0x7f8c8d), QColor(0x16a085),
};
static constexpr int PALETTE_SIZE = sizeof(PALETTE) / sizeof(PALETTE[0]);

ReportModel::ReportModel(Database *db, Engine *engine, QObject *parent)
    : QAbstractListModel(parent)
    , m_db(db)
{
    connect(engine, &Engine::statsChanged, this, &ReportModel::reload);
    reload();
}

void ReportModel::setRangeMode(int mode)
{
    if (m_rangeMode == mode) {
        return;
    }
    m_rangeMode = mode;
    Q_EMIT rangeModeChanged();
    reload();
}

void ReportModel::setByCategory(bool byCategory)
{
    if (m_byCategory == byCategory) {
        return;
    }
    m_byCategory = byCategory;
    Q_EMIT byCategoryChanged();
    reload();
}

QString ReportModel::totalText() const
{
    return Engine::formatDuration(m_total);
}

int ReportModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant ReportModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size()) {
        return {};
    }
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case AppIdRole:
        return row.appId;
    case NameRole:
        return row.name;
    case CategoryRole:
        return row.category;
    case SecondsRole:
        return row.seconds;
    case DurationRole:
        return Engine::formatDuration(row.seconds);
    case PercentRole:
        return m_total > 0 ? double(row.seconds) / double(m_total) : 0.0;
    case ColorRole:
        return PALETTE[index.row() % PALETTE_SIZE];
    }
    return {};
}

QHash<int, QByteArray> ReportModel::roleNames() const
{
    return {
        {AppIdRole, "appId"},
        {NameRole, "name"},
        {CategoryRole, "category"},
        {SecondsRole, "seconds"},
        {DurationRole, "duration"},
        {PercentRole, "percent"},
        {ColorRole, "color"},
    };
}

void ReportModel::reload()
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    qint64 from = 0;
    switch (m_rangeMode) {
    case 1:
        from = now - 7 * 86400;
        break;
    case 2:
        from = now - 30 * 86400;
        break;
    default:
        from = QDate::currentDate().startOfDay().toSecsSinceEpoch();
        break;
    }

    beginResetModel();
    m_rows.clear();
    m_total = 0;
    const auto totals = m_byCategory ? m_db->categoryTotals(from, now) : m_db->appTotals(from, now);
    for (const auto &t : totals) {
        const QString name = m_byCategory ? t.category : Engine::prettyAppName(t.appId);
        m_rows.append({t.appId, name, t.category, t.seconds});
        m_total += t.seconds;
    }
    endResetModel();
    Q_EMIT totalsChanged();
}
