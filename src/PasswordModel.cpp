#include "PasswordModel.h"

#include <QStringList>
#include <algorithm>

PasswordModel::PasswordModel(QObject *parent)
    : QAbstractTableModel(parent) {
}

int PasswordModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_filteredEntries.size();
}

int PasswordModel::columnCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant PasswordModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= m_filteredEntries.size())
        return {};

    const auto &entry = m_filteredEntries.at(index.row());
    if (role == Qt::ToolTipRole)
        return entry.notes;

    if (role == Qt::TextAlignmentRole)
        return QVariant::fromValue(Qt::AlignVCenter | Qt::AlignLeft);

    if (role != Qt::DisplayRole)
        return {};

    switch (index.column()) {
    case Title: return entry.title;
    case Username: return entry.username;
    case Password: return QString(entry.password.size(), QLatin1Char('*'));
    case Url: return entry.url;
    case Category: return entry.category;
    case Updated: return entry.updatedAt.toLocalTime().toString("dd.MM.yyyy HH:mm");
    default: return {};
    }
}

QVariant PasswordModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    switch (section) {
    case Title: return tr("Название");
    case Username: return tr("Логин");
    case Password: return tr("Пароль");
    case Url: return tr("Сайт");
    case Category: return tr("Категория");
    case Updated: return tr("Обновлено");
    default: return {};
    }
}

Qt::ItemFlags PasswordModel::flags(const QModelIndex &index) const {
    if (!index.isValid())
        return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

void PasswordModel::setEntries(QVector<PasswordEntry> entries) {
    beginResetModel();
    m_entries = std::move(entries);
    rebuildFilter();
    endResetModel();
}

const QVector<PasswordEntry> &PasswordModel::entries() const {
    return m_entries;
}

PasswordEntry PasswordModel::entryAt(int row) const {
    return row >= 0 && row < m_filteredEntries.size()
               ? m_filteredEntries.at(row)
               : PasswordEntry{};
}

void PasswordModel::upsert(const PasswordEntry &entry) {
    beginResetModel();
    const int sourceIndex = std::find_if(m_entries.cbegin(), m_entries.cend(),
                                         [&entry](const auto &item) { return item.id == entry.id; })
                                - m_entries.cbegin();
    if (sourceIndex < m_entries.size()) {
        m_entries[sourceIndex] = entry;
    } else {
        m_entries.append(entry);
    }
    rebuildFilter();
    endResetModel();
}

void PasswordModel::removeAt(int row) {
    if (row < 0 || row >= m_filteredEntries.size())
        return;
    const int id = m_filteredEntries.at(row).id;
    const auto it = std::find_if(m_entries.begin(), m_entries.end(),
                                 [id](const auto &entry) { return entry.id == id; });
    if (it != m_entries.end()) {
        beginResetModel();
        m_entries.erase(it);
        rebuildFilter();
        endResetModel();
    }
}

void PasswordModel::setFilter(const QString &filter) {
    m_filter = filter.trimmed();
    beginResetModel();
    rebuildFilter();
    endResetModel();
}

void PasswordModel::rebuildFilter() {
    m_filteredEntries.clear();
    const QString needle = m_filter.toCaseFolded();
    for (const auto &entry : m_entries) {
        const QString haystack = QStringList{entry.title, entry.username, entry.url,
                                             entry.category, entry.notes}
                                     .join(QChar(' '))
                                     .toCaseFolded();
        if (needle.isEmpty() || haystack.contains(needle))
            m_filteredEntries.append(entry);
    }
}
