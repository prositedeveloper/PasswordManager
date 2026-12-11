#pragma once

#include "PasswordEntry.h"

#include <QAbstractTableModel>
#include <QVector>

class PasswordModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column { Title, Username, Password, Url, Category, Updated, ColumnCount };

    explicit PasswordModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    int columnCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;

    void setEntries(QVector<PasswordEntry> entries);
    const QVector<PasswordEntry> &entries() const;
    PasswordEntry entryAt(int row) const;
    void upsert(const PasswordEntry &entry);
    void removeAt(int row);
    void setFilter(const QString &filter);

private:
    QVector<PasswordEntry> m_entries;
    QVector<PasswordEntry> m_filteredEntries;
    QString m_filter;

    void rebuildFilter();
};
