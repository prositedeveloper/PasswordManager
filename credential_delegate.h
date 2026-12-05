#ifndef CREDENTIAL_DELEGATE_H
#define CREDENTIAL_DELEGATE_H

#include <QStyledItemDelegate>

class CredentialDelegate : public QStyledItemDelegate
{
public:
    explicit CredentialDelegate(QObject *parent = nullptr);

    QWidget *createEditor(QWidget *parent,
                          const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor,
                      QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor,
                              const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;
    void paint(QPainter *painter,
               const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
};

#endif // CREDENTIAL_DELEGATE_H
