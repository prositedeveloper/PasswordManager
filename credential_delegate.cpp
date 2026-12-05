#include "credential_delegate.h"

#include <QColor>
#include <QDebug>
#include <QLineEdit>
#include <QPainter>
#include <QPen>
#include <QStyle>

CredentialDelegate::CredentialDelegate(QObject *parent)
    : QStyledItemDelegate(parent)
{
    qDebug() << "[DELEGATE] CredentialDelegate created";
}

QWidget *CredentialDelegate::createEditor(QWidget *parent,
                                          const QStyleOptionViewItem &option,
                                          const QModelIndex &index) const
{
    Q_UNUSED(option);
    Q_UNUSED(index);
    qDebug() << "[EDITOR] createEditor";
    return new QLineEdit(parent);
}

void CredentialDelegate::setEditorData(QWidget *editor,
                                       const QModelIndex &index) const
{
    auto *lineEdit = qobject_cast<QLineEdit *>(editor);
    if (lineEdit == nullptr) {
        qWarning() << "[EDITOR] Cannot load data into a non-QLineEdit editor";
        return;
    }

    lineEdit->setText(index.data(Qt::EditRole).toString());
    qDebug() << "[EDITOR] setEditorData";
}

void CredentialDelegate::setModelData(QWidget *editor,
                                      QAbstractItemModel *model,
                                      const QModelIndex &index) const
{
    auto *lineEdit = qobject_cast<QLineEdit *>(editor);
    if (lineEdit == nullptr) {
        qWarning() << "[EDITOR] Cannot save data from a non-QLineEdit editor";
        return;
    }
    if (model == nullptr) {
        qWarning() << "[EDITOR] Cannot save data without a model";
        return;
    }

    if (!model->setData(index, lineEdit->text().trimmed(), Qt::EditRole)) {
        qWarning() << "[EDITOR] Model rejected the edited value";
        return;
    }
    qDebug() << "[EDITOR] setModelData";
}

void CredentialDelegate::updateEditorGeometry(
    QWidget *editor,
    const QStyleOptionViewItem &option,
    const QModelIndex &index) const
{
    Q_UNUSED(index);
    editor->setGeometry(option.rect);
}

void CredentialDelegate::paint(QPainter *painter,
                               const QStyleOptionViewItem &option,
                               const QModelIndex &index) const
{
    if (option.state & QStyle::State_Selected) {
        painter->save();
        painter->fillRect(option.rect,
                          option.palette.brush(QPalette::Highlight));
        painter->restore();
    }

    constexpr int gutter = 18;
    QStyleOptionViewItem textOption(option);
    textOption.rect.adjust(gutter, 0, 0, 0);
    QStyledItemDelegate::paint(painter, textOption, index);

    painter->save();
    const QRect rect = option.rect;
    constexpr int markerSize = 6;

    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(option.state & QStyle::State_Selected
                          ? option.palette.color(QPalette::HighlightedText)
                          : QColor("#2ecc71"));
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(rect.left() + (gutter - markerSize) / 2,
                         rect.center().y() - markerSize / 2,
                         markerSize,
                         markerSize);

    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(QColor(0, 0, 0, 40), 1));
    painter->drawRect(rect.adjusted(1, 1, -1, -1));
    painter->restore();

    qDebug() << "[PAINT] credential row" << index.row();
}
