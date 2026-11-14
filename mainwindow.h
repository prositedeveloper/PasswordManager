#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QPointer>
#include <QVBoxLayout>
#include <QWidget>
#include "widgets.h"

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void moveEntryWidget();       
    void deletePanel();           
    void demoDetaching();         

private:
    void setupUi();
    void setStatus(const QString &text);

    QPointer<QVBoxLayout> m_rootLayout;

    QPointer<LogLabel>    m_title;
    QPointer<LogLineEdit> m_search;
    QPointer<LogLabel>    m_status;

    QPointer<LogPanel>    m_panel;
    QPointer<QVBoxLayout> m_panelLayout;

    QPointer<LogButton>   m_movable;

    QPointer<LogButton>   m_moveButton;
    QPointer<LogButton>   m_deleteButton;
};

#endif // MAINWINDOW_H