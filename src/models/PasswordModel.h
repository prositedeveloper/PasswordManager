#pragma once

#include "PasswordEntry.h"

#include <QAbstractTableModel>
#include <QVector>

/**
 * @file PasswordModel.h
 * @brief Табличная модель Qt со фильтрацией и сортировкой записей паролей.
 *
 * Назначение:
 *   Мост между хранилищем PasswordEntry и QTableView. Хранит полный
 *   список записей и его отфильтрованную/отсортированную копию,
 *   предоставляет данные для колонок таблицы, поддерживает поиск,
 *   фильтрацию по категории и статусу, сортировку по столбцам,
 *   добавление, обновление и удаление записей.
 *
 * Колонки (enum Column):
 *   Title, Username, Password, Url, Category, Status, Updated.
 *
 * Потокобезопасность:
 *   Модель предназначена для использования в UI-потоке.
 */

class PasswordModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column {
        Title,
        Username,
        Password,
        Url,
        Category,
        Status,
        Updated,
        ColumnCount
    };

    explicit PasswordModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    /** Сортировка, вызывается QTableView при щелчке по заголовку столбца. */
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    void setEntries(QVector<PasswordEntry> entries);
    const QVector<PasswordEntry> &entries() const;
    PasswordEntry entryAt(int row) const;
    void upsert(const PasswordEntry &entry);
    void removeAt(int row);

    void setFilter(const QString &filter);
    void setCategoryFilter(const QString &category);
    void setStatusFilter(const QString &status);

private:
    QVector<PasswordEntry> m_entries;
    QVector<PasswordEntry> m_filteredEntries;
    QString m_filter;
    QString m_categoryFilter;
    QString m_statusFilter;
    int m_sortColumn = Title;
    Qt::SortOrder m_sortOrder = Qt::AscendingOrder;

    void rebuildFilter();
};
