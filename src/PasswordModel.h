#pragma once

#include "PasswordEntry.h"

#include <QAbstractTableModel>
#include <QVector>

/**
 * @file PasswordModel.h
 * @brief Табличная модель Qt для отображения списка записей паролей.
 *
 * Назначение:
 *   Мост между хранилищем PasswordEntry и QTableView. Хранит полный
 *   список записей и его отфильтрованную копию, предоставляет данные
 *   для колонок таблицы, поддерживает поиск по подстроке, добавление,
 *   обновление и удаление записей.
 *
 * Колонки (enum Column):
 *   - Title     — название сервиса/сайта;
 *   - Username  — логин;
 *   - Password  — пароль (в представлении может маскироваться);
 *   - Url       — ссылка;
 *   - Category  — категория;
 *   - Updated   — дата последнего изменения.
 *   ColumnCount — служебное значение, общее число колонок.
 *
 * Фильтрация:
 *   setFilter() задаёт подстроку; модель перестраивает m_filteredEntries,
 *   оставляя записи, у которых искомая подстрока встречается в одном из
 *   текстовых полей (title/username/url/category — конкретика в .cpp).
 *   Пустая строка сбрасывает фильтр.
 *
 * Использование:
 *   PasswordModel *model = new PasswordModel(this);
 *   model->setEntries(repo->all());
 *   table->setModel(model);
 *   connect(searchEdit, &QLineEdit::textChanged,
 *           model,      &PasswordModel::setFilter);
 *
 * Потокобезопасность:
 *   Модель предназначена для использования в UI-потоке.
 */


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
