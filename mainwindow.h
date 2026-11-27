#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMetaObject>
#include <QPointer>
#include <QList>
#include <QTimer>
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
    void toggleSearch();

private:
    void setupUi();
    void setStatus(const QString &text);
    void applySearch();

    QPointer<QVBoxLayout> m_rootLayout;

    QPointer<LogLabel>    m_title;
    QPointer<LogLineEdit> m_search;
    QPointer<LogLabel>    m_status;
    QPointer<QTimer>      m_searchTimer;
    QMetaObject::Connection m_searchConnection;
    bool m_searchPaused = false;

    QPointer<LogPanel>    m_panel;
    QPointer<QVBoxLayout> m_panelLayout;

    QList<QPointer<LogButton>> m_searchEntries;
    QPointer<LogButton>   m_movable;

    QPointer<LogButton>   m_moveButton;
    QPointer<LogButton>   m_deleteButton;
    QPointer<LogButton>   m_searchToggle;
};

#endif // MAINWINDOW_H