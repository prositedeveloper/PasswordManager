#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMetaObject>
#include <QPointer>
#include <QList>
#include <QFormLayout>
#include <QListView>
#include <QResizeEvent>
#include <QSortFilterProxyModel>
#include <QStringListModel>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QColor>
#include "widgets.h"

class DrawingCanvas;
class QCheckBox;
class QComboBox;
class QCloseEvent;
class QEvent;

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
    void toggleSearchPolicy();
    void toggleLayoutDensity();
    void dumpLayoutDiagnostics();
    void addCredential();
    void removeSelectedCredential();
    void clearCredentials();
    void selectDrawingLine();
    void selectDrawingRect();
    void selectDrawingEllipse();
    void selectDrawingColor(int index);
    void toggleDrawingAntialiasing(bool on);
    void clearDrawingCanvas();
    void refreshDrawingStatus(int count);

private:
    void setupUi();
    void setStatus(const QString &text);
    void applySearch();

    QPointer<QVBoxLayout> m_rootLayout;
    QPointer<QFormLayout> m_searchForm;

    QPointer<LogLabel>    m_title;
    QPointer<LogLineEdit> m_search;
    QPointer<LogLabel>    m_status;
    QPointer<QTimer>      m_searchTimer;
    QMetaObject::Connection m_searchConnection;
    bool m_searchPaused = false;

    QPointer<LogPanel>    m_panel;
    QPointer<QVBoxLayout> m_panelLayout;
    QPointer<QStringListModel> m_credentialsModel;
    QPointer<QSortFilterProxyModel> m_credentialsProxy;
    QPointer<QListView> m_credentialsView;
    QPointer<LogLineEdit> m_credentialInput;
    QPointer<LogButton> m_addCredentialButton;
    QPointer<LogButton> m_removeCredentialButton;
    QPointer<LogButton> m_clearCredentialsButton;

    QList<QPointer<LogButton>> m_searchEntries;
    QPointer<LogButton>   m_movable;

    QPointer<LogButton>   m_moveButton;
    QPointer<LogButton>   m_deleteButton;
    QPointer<LogButton>   m_searchToggle;
    QPointer<LogButton>   m_policyToggle;
    QPointer<LogButton>   m_densityToggle;
    QPointer<LogButton>   m_diagnosticsButton;
    bool m_searchExpands = true;
    bool m_compactLayout = true;

    QPointer<DrawingCanvas> m_drawingCanvas;
    QPointer<LogButton> m_drawingLineButton;
    QPointer<LogButton> m_drawingRectButton;
    QPointer<LogButton> m_drawingEllipseButton;
    QPointer<QComboBox> m_drawingColorCombo;
    QPointer<QCheckBox> m_drawingAntialiasing;
    QPointer<LogButton> m_drawingClearButton;

protected:
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
};

#endif // MAINWINDOW_H
