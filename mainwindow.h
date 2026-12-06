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
#include "widgets.h"

class QCheckBox;
class QComboBox;
class QCloseEvent;
class QEvent;
class QLabel;
class QLineEdit;
class QPushButton;
class QPlainTextEdit;
class QFileSystemModel;
class QFileSystemWatcher;
class QTreeView;
class QSplitter;
class QLabel;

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
    void lab10ChooseRoot();
    void lab10CreateDirectory();
    void lab10Copy();
    void lab10Rename();
    void lab10Delete();
    void lab10ContextMenu(const QPoint &pos);
    void lab10RefreshMetadata();
    void lab10PreviewText();
    void lab10SaveJson();
    void lab10LoadJson();
    void lab10ExportText();
    void lab10ImportText();
    void lab10ExportBinary();
    void lab10ImportBinary();
    void lab10DirectoryChanged(const QString &path);
    void lab10WatchedFileChanged(const QString &path);

private:
    void setupUi();
    void setStatus(const QString &text);
    void applySearch();
    QString lab10CurrentPath() const;
    QString lab10DataDirectory() const;
    QString lab10DefaultJsonPath() const;
    void lab10Log(const QString &text);
    void lab10Warn(const QString &text);
    void lab10WatchDirectory(const QString &path);
    bool lab10SaveCredentialsJson(const QString &path, QString *error);
    bool lab10LoadCredentialsJson(const QString &path, QString *error);
    bool lab10ExportCredentialsText(const QString &path, QString *error);
    bool lab10ImportCredentialsText(const QString &path, QString *error);
    bool lab10ExportCredentialsBinary(const QString &path, QString *error);
    bool lab10ImportCredentialsBinary(const QString &path, QString *error);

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

    QFileSystemModel *m_lab10Model = nullptr;
    QTreeView *m_lab10Tree = nullptr;
    QFileSystemWatcher *m_lab10Watcher = nullptr;
    QPlainTextEdit *m_lab10Metadata = nullptr;
    QLabel *m_lab10Status = nullptr;
    QString m_lab10WatchedDirectory;

protected:
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

};

#endif // MAINWINDOW_H
