#include "PasswordModel.h"

#include <QStringList>
#include <algorithm>

PasswordModel::PasswordModel(QObject *parent)
    : QAbstractTableModel(parent) {
}

// Возвращает число строк с учётом фильтров.
int PasswordModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : m_filteredEntries.size();
}

// Возвращает число столбцов модели.
int PasswordModel::columnCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

// Отдаёт данные ячейки для отображения или роли.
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
    case Category: return entry.category.isEmpty() ? tr("Без категории") : entry.category;
    case Status: return entry.status.isEmpty() ? tr("Активен") : entry.status;
    case Updated: return entry.updatedAt.toLocalTime().toString(QStringLiteral("dd.MM.yyyy HH:mm"));
    default: return {};
    }
}

// Формирует заголовки столбцов.
QVariant PasswordModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    switch (section) {
    case Title: return tr("Название");
    case Username: return tr("Логин");
    case Password: return tr("Пароль");
    case Url: return tr("Сайт");
    case Category: return tr("Категория");
    case Status: return tr("Статус");
    case Updated: return tr("Обновлено");
    default: return {};
    }
}

// Задаёт флаги элементов таблицы.
Qt::ItemFlags PasswordModel::flags(const QModelIndex &index) const {
    if (!index.isValid())
        return Qt::NoItemFlags;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
}

// Сортирует записи по столбцу и направлению.
void PasswordModel::sort(int column, Qt::SortOrder order) {
    if (column < 0 || column >= ColumnCount)
        return;
    m_sortColumn = column;
    m_sortOrder = order;
    beginResetModel();
    rebuildFilter();
    endResetModel();
}

// Заменяет набор записей модели.
void PasswordModel::setEntries(QVector<PasswordEntry> entries) {
    beginResetModel();
    m_entries = std::move(entries);
    rebuildFilter();
    endResetModel();
}

// Возвращает текущий набор записей.
const QVector<PasswordEntry> &PasswordModel::entries() const {
    return m_entries;
}

// Возвращает запись по номеру строки.
PasswordEntry PasswordModel::entryAt(int row) const {
    return row >= 0 && row < m_filteredEntries.size()
               ? m_filteredEntries.at(row)
               : PasswordEntry{};
}

// Добавляет или обновляет запись в модели.
void PasswordModel::upsert(const PasswordEntry &entry) {
    beginResetModel();
    const int sourceIndex = std::find_if(m_entries.cbegin(), m_entries.cend(),
                                         [&entry](const auto &item) { return item.id == entry.id; })
                                - m_entries.cbegin();
    if (sourceIndex < m_entries.size())
        m_entries[sourceIndex] = entry;
    else
        m_entries.append(entry);
    rebuildFilter();
    endResetModel();
}

// Удаляет запись из модели по номеру строки.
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

// Устанавливает строку поиска.
void PasswordModel::setFilter(const QString &filter) {
    m_filter = filter.trimmed();
    beginResetModel();
    rebuildFilter();
    endResetModel();
}

// Устанавливает фильтр по категории.
void PasswordModel::setCategoryFilter(const QString &category) {
    m_categoryFilter = category;
    beginResetModel();
    rebuildFilter();
    endResetModel();
}

// Устанавливает фильтр по статусу.
void PasswordModel::setStatusFilter(const QString &status) {
    m_statusFilter = status;
    beginResetModel();
    rebuildFilter();
    endResetModel();
}

// Пересобирает видимые строки по всем фильтрам.
void PasswordModel::rebuildFilter() {
    m_filteredEntries.clear();
    const QString needle = m_filter.toCaseFolded();
    for (const auto &entry : m_entries) {
        if (!m_categoryFilter.isEmpty() && entry.category != m_categoryFilter)
            continue;
        if (!m_statusFilter.isEmpty() && entry.status != m_statusFilter)
            continue;

        const QString haystack = QStringList{entry.title, entry.username, entry.url,
                                             entry.category, entry.status, entry.notes}
                                     .join(QChar(' '))
                                     .toCaseFolded();
        if (needle.isEmpty() || haystack.contains(needle))
            m_filteredEntries.append(entry);
    }

    // Сортировка применяется к уже отфильтрованной выборке.
    const bool ascending = m_sortOrder == Qt::AscendingOrder;
    std::stable_sort(m_filteredEntries.begin(), m_filteredEntries.end(),
                     [this, ascending](const PasswordEntry &lhs, const PasswordEntry &rhs) {
                         int comparison = 0;
                         switch (m_sortColumn) {
                         case Title: comparison = lhs.title.compare(rhs.title, Qt::CaseInsensitive); break;
                         case Username: comparison = lhs.username.compare(rhs.username, Qt::CaseInsensitive); break;
                         case Password: comparison = lhs.password.compare(rhs.password, Qt::CaseInsensitive); break;
                         case Url: comparison = lhs.url.compare(rhs.url, Qt::CaseInsensitive); break;
                         case Category: comparison = lhs.category.compare(rhs.category, Qt::CaseInsensitive); break;
                         case Status: comparison = lhs.status.compare(rhs.status, Qt::CaseInsensitive); break;
                         case Updated: comparison = lhs.updatedAt < rhs.updatedAt ? -1 : (lhs.updatedAt > rhs.updatedAt ? 1 : 0); break;
                         default: break;
                         }
                         return ascending ? comparison < 0 : comparison > 0;
                     });
}
