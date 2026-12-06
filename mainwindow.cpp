#include "mainwindow.h"
#include "credential_delegate.h"
#include <QLabel>
#include <QFile>
#include <QFileDialog>
#include <QPlainTextEdit>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDebug>
#include <QCheckBox>
#include <QComboBox>
#include <QDropEvent>
#include <QDir>
#include <QEvent>
#include <QHBoxLayout>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLineEdit>
#include <QListView>
#include <QMessageBox>
#include <QMimeData>
#include <QShortcut>
#include <QSortFilterProxyModel>
#include <QSizePolicy>
#include <QStringListModel>
#include <QStandardPaths>
#include <QTextStream>
#include <QAction>
#include <QDataStream>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QMenu>
#include <QSaveFile>
#include <QSplitter>
#include <QStorageInfo>
#include <QTreeView>

namespace {

const char *policyName(QSizePolicy::Policy policy)
{
    switch (policy) {
    case QSizePolicy::Fixed: return "Fixed";
    case QSizePolicy::Minimum: return "Minimum";
    case QSizePolicy::Maximum: return "Maximum";
    case QSizePolicy::Preferred: return "Preferred";
    case QSizePolicy::Expanding: return "Expanding";
    case QSizePolicy::MinimumExpanding: return "MinimumExpanding";
    case QSizePolicy::Ignored: return "Ignored";
    }
    return "Unknown";
}

bool containsLineBreak(const QString &text)
{
    return text.contains(QLatin1Char('\n')) || text.contains(QLatin1Char('\r'));
}

}

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();

    m_lab10Watcher = new QFileSystemWatcher(this);
    connect(m_lab10Watcher, &QFileSystemWatcher::directoryChanged,
            this, &MainWindow::lab10DirectoryChanged);
    connect(m_lab10Watcher, &QFileSystemWatcher::fileChanged,
            this, &MainWindow::lab10WatchedFileChanged);

    const QString jsonPath = lab10DefaultJsonPath();
    if (QFile::exists(jsonPath)) {
        QString error;
        if (lab10LoadCredentialsJson(jsonPath, &error))
            lab10Log("[ЛБ10] JSON с записями восстановлен: " + jsonPath);
        else
            lab10Log("[ЛБ10] Ошибка восстановления JSON: " + error);
        m_lab10Watcher->addPath(jsonPath);
    }
    lab10RefreshMetadata();
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setObjectName("MainWindow");
    setWindowTitle("Менеджер паролей — события, компоновка и графический холст");
    resize(680, 820);
    setMinimumSize(520, 650);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(16, 16, 16, 16);
    m_rootLayout->setSpacing(10);

    m_title = new LogLabel("Менеджер паролей: дерево объектов Qt", this);
    m_rootLayout->addWidget(m_title.data());

    m_searchForm = new QFormLayout;
    m_searchForm->setContentsMargins(0, 0, 0, 0);
    m_searchForm->setHorizontalSpacing(10);
    m_searchForm->setVerticalSpacing(6);
    m_search = new LogLineEdit(this);
    m_search->setPlaceholderText("Поиск по записям (Ctrl+F)");
    m_search->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_searchForm->addRow("Поиск записей:", m_search.data());
    m_rootLayout->addLayout(m_searchForm.data());

    m_status = new LogLabel("Статус: приложение запущено", this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status.data());

    m_panel = new LogPanel("Группа: Соцсети", this);
    connect(m_panel.data(), &LogPanel::clicked, this, [this]() {
        setStatus("Панель получила событие mousePressEvent. "
                  "Сигнал clicked обработан главным окном.");
    });
    m_panel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_panel->setMinimumHeight(140);
    m_rootLayout->addWidget(m_panel.data(), 1);
    m_panelLayout = new QVBoxLayout(m_panel.data());
    m_panelLayout->setContentsMargins(10, 10, 10, 10);
    m_panelLayout->setSpacing(8);

    m_credentialsModel = new QStringListModel(this);
    m_credentialsModel->setStringList({
        "Почта — example@mail.com",
        "Социальная сеть — user123",
        "Облачное хранилище — user@example.com"
    });

    m_credentialsProxy = new QSortFilterProxyModel(this);
    m_credentialsProxy->setSourceModel(m_credentialsModel.data());
    m_credentialsProxy->setFilterCaseSensitivity(Qt::CaseInsensitive);

    m_credentialsView = new QListView(m_panel.data());
    m_credentialsView->setModel(m_credentialsProxy.data());
    m_credentialsView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_credentialsView->setEditTriggers(QAbstractItemView::DoubleClicked);
    m_credentialsView->setItemDelegate(
        new CredentialDelegate(m_credentialsView.data()));
    m_panelLayout->addWidget(m_credentialsView.data(), 1);

    auto *credentialInputRow = new QHBoxLayout;
    m_credentialInput = new LogLineEdit(m_panel.data());
    m_credentialInput->setPlaceholderText("Сервис — имя пользователя (Ctrl+S добавляет)");
    m_addCredentialButton = new LogButton("Добавить", m_panel.data());
    m_addCredentialButton->setToolTip("Добавить запись (Ctrl+S)");
    credentialInputRow->addWidget(m_credentialInput.data(), 1);
    credentialInputRow->addWidget(m_addCredentialButton.data());
    m_panelLayout->addLayout(credentialInputRow);
    connect(m_addCredentialButton.data(), &QPushButton::clicked,
            this, &MainWindow::addCredential);
    connect(m_credentialInput.data(), &QLineEdit::returnPressed,
            this, &MainWindow::addCredential);

    auto *credentialActions = new QHBoxLayout;
    m_removeCredentialButton = new LogButton("Удалить выбранную", m_panel.data());
    m_clearCredentialsButton = new LogButton("Очистить список", m_panel.data());
    m_removeCredentialButton->setEnabled(false);
    credentialActions->addWidget(m_removeCredentialButton.data());
    credentialActions->addWidget(m_clearCredentialsButton.data());
    credentialActions->addStretch();
    m_panelLayout->addLayout(credentialActions);
    connect(m_removeCredentialButton.data(), &QPushButton::clicked,
            this, &MainWindow::removeSelectedCredential);
    connect(m_clearCredentialsButton.data(), &QPushButton::clicked,
            this, &MainWindow::clearCredentials);
    connect(m_credentialsView->selectionModel(),
            &QItemSelectionModel::selectionChanged, this,
            [this](const QItemSelection &, const QItemSelection &) {
                if (!m_credentialsView.isNull()
                    && !m_removeCredentialButton.isNull()) {
                    m_removeCredentialButton->setEnabled(
                        m_credentialsView->currentIndex().isValid());
                }
            });

    auto *staticEntry = new LogButton("Демо-поиск: example@mail.com", m_panel.data());
    staticEntry->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_panelLayout->addWidget(staticEntry);
    m_searchEntries.append(staticEntry);

    m_movable = new LogButton("Демо владения: vk.com (в панели)", m_panel.data());
    m_movable->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_panelLayout->addWidget(m_movable.data());
    m_searchEntries.append(m_movable);

    m_searchTimer = new QTimer(this);
    m_searchTimer->setSingleShot(true);
    m_searchTimer->setInterval(300);
    connect(m_searchTimer.data(), &QTimer::timeout, this, [this]() {
        applySearch();
    });
    m_searchConnection = connect(m_search.data(), &QLineEdit::textChanged, this, [this]() {
        m_searchTimer->start();
    });

    auto *adaptiveControls = new QHBoxLayout;
    m_policyToggle = new LogButton("Поле: растёт", this);
    m_policyToggle->setToolTip("Переключить ширину поля поиска между растущей и фиксированной");
    connect(m_policyToggle.data(), &QPushButton::clicked,
            this, &MainWindow::toggleSearchPolicy);
    adaptiveControls->addWidget(m_policyToggle.data());

    m_densityToggle = new LogButton("Отступы: компактные", this);
    m_densityToggle->setToolTip("Переключить плотность отступов в окне и панели записей");
    connect(m_densityToggle.data(), &QPushButton::clicked,
            this, &MainWindow::toggleLayoutDensity);
    adaptiveControls->addWidget(m_densityToggle.data());

    m_diagnosticsButton = new LogButton("Дамп адаптации", this);
    m_diagnosticsButton->setToolTip("Вывести размеры и политики размеров виджетов в Application Output");
    connect(m_diagnosticsButton.data(), &QPushButton::clicked,
            this, &MainWindow::dumpLayoutDiagnostics);
    adaptiveControls->addWidget(m_diagnosticsButton.data());
    m_rootLayout->addLayout(adaptiveControls);

    auto *searchActions = new QHBoxLayout;
    m_searchToggle = new LogButton("Поиск: включён", this);
    connect(m_searchToggle.data(), &QPushButton::clicked,
            this, &MainWindow::toggleSearch);
    searchActions->addWidget(m_searchToggle.data());

    m_moveButton = new LogButton("Переместить запись", this);
    m_moveButton->setToolTip("Переместить тестовую запись между панелью и главным окном");
    connect(m_moveButton.data(), &QPushButton::clicked,
            this, &MainWindow::moveEntryWidget);
    searchActions->addWidget(m_moveButton.data());
    m_rootLayout->addLayout(searchActions);

    auto *panelActions = new QHBoxLayout;
    m_deleteButton = new LogButton("Удалить панель", this);
    m_deleteButton->setToolTip("Удалить панель записей через deleteLater()");
    connect(m_deleteButton.data(), &QPushButton::clicked,
            this, &MainWindow::deletePanel);
    panelActions->addWidget(m_deleteButton.data());

    LogButton *detachButton = new LogButton("Демо отвязки виджета", this);
    detachButton->setToolTip("Показать setParent(nullptr) и изменение дерева объектов");
    connect(detachButton, &QPushButton::clicked,
            this, &MainWindow::demoDetaching);
    panelActions->addWidget(detachButton);
    m_rootLayout->addLayout(panelActions);

    auto *lab10Title = new LogLabel("Лабораторная №10: файловый менеджер", this);
    m_rootLayout->addWidget(lab10Title);

    auto *lab10Controls = new QHBoxLayout;
    auto *lab10RootButton = new LogButton("ЛБ10: Корень", this);
    auto *lab10MkdirButton = new LogButton("ЛБ10: Папка", this);
    auto *lab10PreviewButton = new LogButton("ЛБ10: Просмотр TXT", this);
    lab10Controls->addWidget(lab10RootButton);
    lab10Controls->addWidget(lab10MkdirButton);
    lab10Controls->addWidget(lab10PreviewButton);
    lab10Controls->addStretch();
    m_rootLayout->addLayout(lab10Controls);

    auto *lab10Splitter = new QSplitter(Qt::Horizontal, this);
    m_lab10Model = new QFileSystemModel(lab10Splitter);
    m_lab10Model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);
    m_lab10Model->setReadOnly(false);
    const QString lab10Root = QDir::homePath();
    m_lab10Model->setRootPath(lab10Root);

    m_lab10Tree = new QTreeView(lab10Splitter);
    m_lab10Tree->setModel(m_lab10Model);
    m_lab10Tree->setRootIndex(m_lab10Model->index(lab10Root));
    m_lab10Tree->hideColumn(1);
    m_lab10Tree->hideColumn(2);
    m_lab10Tree->hideColumn(3);
    m_lab10Tree->header()->setStretchLastSection(true);
    m_lab10Tree->setContextMenuPolicy(Qt::CustomContextMenu);
    lab10Splitter->addWidget(m_lab10Tree);

    auto *lab10Right = new QWidget(lab10Splitter);
    auto *lab10RightLayout = new QVBoxLayout(lab10Right);
    lab10RightLayout->setContentsMargins(0, 0, 0, 0);
    m_lab10Metadata = new QPlainTextEdit(lab10Right);
    m_lab10Metadata->setReadOnly(true);
    m_lab10Metadata->setMaximumHeight(180);
    lab10RightLayout->addWidget(new QLabel("Метаданные файла:", lab10Right));
    lab10RightLayout->addWidget(m_lab10Metadata, 1);

    auto *lab10SaveRow = new QHBoxLayout;
    auto *lab10SaveJson = new LogButton("JSON: сохранить", lab10Right);
    auto *lab10LoadJson = new LogButton("JSON: загрузить", lab10Right);
    lab10SaveRow->addWidget(lab10SaveJson);
    lab10SaveRow->addWidget(lab10LoadJson);
    lab10RightLayout->addLayout(lab10SaveRow);

    auto *lab10TextRow = new QHBoxLayout;
    auto *lab10ExportText = new LogButton("TXT: экспорт", lab10Right);
    auto *lab10ImportText = new LogButton("TXT: импорт", lab10Right);
    lab10TextRow->addWidget(lab10ExportText);
    lab10TextRow->addWidget(lab10ImportText);
    lab10RightLayout->addLayout(lab10TextRow);

    auto *lab10BinaryRow = new QHBoxLayout;
    auto *lab10ExportBinary = new LogButton("BIN: экспорт", lab10Right);
    auto *lab10ImportBinary = new LogButton("BIN: импорт", lab10Right);
    lab10BinaryRow->addWidget(lab10ExportBinary);
    lab10BinaryRow->addWidget(lab10ImportBinary);
    lab10RightLayout->addLayout(lab10BinaryRow);

    lab10Splitter->addWidget(lab10Right);
    lab10Splitter->setStretchFactor(0, 2);
    lab10Splitter->setStretchFactor(1, 1);
    m_rootLayout->addWidget(lab10Splitter, 1);

    m_lab10Status = new QLabel("ЛБ10: файловый менеджер готов", this);
    m_lab10Status->setWordWrap(true);
    m_rootLayout->addWidget(m_lab10Status);

    connect(lab10RootButton, &QPushButton::clicked, this, &MainWindow::lab10ChooseRoot);
    connect(lab10MkdirButton, &QPushButton::clicked, this, &MainWindow::lab10CreateDirectory);
    connect(lab10PreviewButton, &QPushButton::clicked, this, &MainWindow::lab10PreviewText);
    connect(lab10SaveJson, &QPushButton::clicked, this, &MainWindow::lab10SaveJson);
    connect(lab10LoadJson, &QPushButton::clicked, this, &MainWindow::lab10LoadJson);
    connect(lab10ExportText, &QPushButton::clicked, this, &MainWindow::lab10ExportText);
    connect(lab10ImportText, &QPushButton::clicked, this, &MainWindow::lab10ImportText);
    connect(lab10ExportBinary, &QPushButton::clicked, this, &MainWindow::lab10ExportBinary);
    connect(lab10ImportBinary, &QPushButton::clicked, this, &MainWindow::lab10ImportBinary);
    connect(m_lab10Tree, &QTreeView::customContextMenuRequested,
            this, &MainWindow::lab10ContextMenu);
    connect(m_lab10Tree->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this](const QModelIndex &, const QModelIndex &) {
                lab10RefreshMetadata();
            });

    auto *saveShortcut = new QShortcut(QKeySequence::Save, this);
    saveShortcut->setContext(Qt::ApplicationShortcut);
    connect(saveShortcut, &QShortcut::activated,
            this, &MainWindow::addCredential);

    auto *newShortcut = new QShortcut(QKeySequence::New, this);
    newShortcut->setContext(Qt::ApplicationShortcut);
    connect(newShortcut, &QShortcut::activated, this, [this]() {
        if (!m_credentialInput.isNull()) {
            m_credentialInput->clear();
            m_credentialInput->setFocus();
            setStatus("Новая запись: введите сервис и имя пользователя.");
        }
    });

    qApp->installEventFilter(this);
    setStatus("Готово. Все виджеты созданы с родителями. "
              "Ctrl+S — добавить запись, Ctrl+N — новая запись, Ctrl+F — поиск.");
}

bool MainWindow::event(QEvent *event)
{
    const bool handled = QWidget::event(event);
    if (event->type() == QEvent::WindowActivate) {
        qDebug() << "[EVENT] MainWindow activated";
    } else if (event->type() == QEvent::WindowDeactivate) {
        qDebug() << "[EVENT] MainWindow deactivated";
    }
    return handled;
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::KeyPress) {
        const auto *keyEvent = static_cast<QKeyEvent *>(event);
        const Qt::KeyboardModifiers modifiers = keyEvent->modifiers()
            & (Qt::ControlModifier | Qt::ShiftModifier
               | Qt::AltModifier | Qt::MetaModifier);
        if (keyEvent->key() == Qt::Key_F && modifiers == Qt::ControlModifier) {
            if (!m_search.isNull()) {
                m_search->setFocus(Qt::ShortcutFocusReason);
                m_search->selectAll();
                setStatus("Поиск активирован сочетанием Ctrl+F.");
            }
            return true;
        }

        if (watched == m_credentialInput.data()
            && keyEvent->matches(QKeySequence::Paste)
            && containsLineBreak(QApplication::clipboard()->text())) {
            qDebug() << "[FILTER] blocked multiline credential paste";
            setStatus("Вставка заблокирована: запись должна быть в одну строку.");
            return true;
        }
    }

    if (watched == m_credentialInput.data()) {
        if (event->type() == QEvent::InputMethod) {
            const auto *inputEvent = static_cast<QInputMethodEvent *>(event);
            if (containsLineBreak(inputEvent->commitString())) {
                qDebug() << "[FILTER] blocked multiline input method text";
                setStatus("Ввод заблокирован: запись должна быть в одну строку.");
                return true;
            }
        } else if (event->type() == QEvent::Drop) {
            const auto *dropEvent = static_cast<QDropEvent *>(event);
            if (dropEvent->mimeData()->hasText()
                && containsLineBreak(dropEvent->mimeData()->text())) {
                qDebug() << "[FILTER] blocked multiline credential drop";
                setStatus("Перетаскивание заблокировано: запись должна быть в одну строку.");
                return true;
            }
        } else if (event->type() == QEvent::MouseButtonPress) {
            qDebug() << "[EVENT] credential input mouse press";
        }
    }

    return QWidget::eventFilter(watched, event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    const QMessageBox::StandardButton answer = QMessageBox::question(
        this,
        "Завершение работы",
        "Закрыть учебное приложение? Данные модели не сохраняются после выхода.",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);
    if (answer == QMessageBox::Yes) {
        QString error;
        if (!lab10SaveCredentialsJson(lab10DefaultJsonPath(), &error))
            lab10Log("[ЛБ10] Автосохранение не выполнено: " + error);
        event->accept();
    } else {
        event->ignore();
        setStatus("Закрытие отменено.");
    }
}

void MainWindow::setStatus(const QString &text)
{
    if (!m_status.isNull()) {
        m_status->setText(text);
    }
}

void MainWindow::applySearch()
{
    if (m_search.isNull()) {
        return;
    }

    const QString query = m_search->text().trimmed();
    if (!m_credentialsProxy.isNull()) {
        m_credentialsProxy->setFilterFixedString(query);
    }

    int demoMatchCount = 0;
    int demoEntryCount = 0;

    for (const QPointer<LogButton> &entry : m_searchEntries) {
        if (entry.isNull()) {
            continue;
        }

        ++demoEntryCount;
        const bool matches = entry->text().contains(query, Qt::CaseInsensitive);
        entry->setVisible(matches);
        if (matches) {
            ++demoMatchCount;
        }
    }

    const int modelMatches = m_credentialsProxy.isNull()
        ? 0
        : m_credentialsProxy->rowCount();
    const int modelEntries = m_credentialsModel.isNull()
        ? 0
        : m_credentialsModel->rowCount();
    setStatus(QString("Поиск: записей — %1 из %2; демо-виджетов — %3 из %4.")
                  .arg(modelMatches)
                  .arg(modelEntries)
                  .arg(demoMatchCount)
                  .arg(demoEntryCount));
}

void MainWindow::addCredential()
{
    if (m_credentialsModel.isNull() || m_credentialInput.isNull()) {
        setStatus("Список записей недоступен.");
        return;
    }

    const QString text = m_credentialInput->text().trimmed();
    if (text.isEmpty()) {
        setStatus("Введите сервис и имя пользователя.");
        return;
    }

    const int row = m_credentialsModel->rowCount();
    if (!m_credentialsModel->insertRow(row)) {
        setStatus("Не удалось добавить запись в модель.");
        return;
    }
    if (!m_credentialsModel->setData(m_credentialsModel->index(row, 0),
                                     text, Qt::EditRole)) {
        m_credentialsModel->removeRow(row);
        setStatus("Не удалось сохранить запись в модели.");
        return;
    }

    m_credentialInput->clear();
    const QModelIndex proxyIndex =
        m_credentialsProxy->mapFromSource(m_credentialsModel->index(row, 0));
    if (proxyIndex.isValid()) {
        m_credentialsView->setCurrentIndex(proxyIndex);
        m_credentialsView->scrollTo(proxyIndex);
    }
    if (!m_clearCredentialsButton.isNull()) {
        m_clearCredentialsButton->setEnabled(true);
    }

    qDebug() << "[CRUD] addCredential: model row" << row;
    setStatus("Запись добавлена в модель.");
}

void MainWindow::removeSelectedCredential()
{
    if (m_credentialsView.isNull() || m_credentialsModel.isNull()
        || m_credentialsProxy.isNull()) {
        setStatus("Список записей недоступен.");
        return;
    }

    const QModelIndex selected = m_credentialsView->currentIndex();
    if (!selected.isValid()) {
        setStatus("Сначала выберите запись для удаления.");
        return;
    }

    const QModelIndex sourceIndex = m_credentialsProxy->mapToSource(selected);
    if (!m_credentialsModel->removeRow(sourceIndex.row())) {
        setStatus("Не удалось удалить запись из модели.");
        return;
    }

    m_removeCredentialButton->setEnabled(false);
    m_clearCredentialsButton->setEnabled(m_credentialsModel->rowCount() > 0);
    qDebug() << "[CRUD] removeSelectedCredential: model row"
             << sourceIndex.row();
    setStatus("Выбранная запись удалена из модели.");
}

void MainWindow::clearCredentials()
{
    if (m_credentialsModel.isNull()) {
        setStatus("Список записей недоступен.");
        return;
    }

    m_credentialsModel->setStringList({});
    if (!m_removeCredentialButton.isNull()) {
        m_removeCredentialButton->setEnabled(false);
    }
    if (!m_clearCredentialsButton.isNull()) {
        m_clearCredentialsButton->setEnabled(false);
    }
    qDebug() << "[CRUD] clearCredentials: model reset";
    setStatus("Список записей очищен.");
}

void MainWindow::toggleSearch()
{
    if (!m_searchPaused) {
        QObject::disconnect(m_searchConnection);
        m_searchPaused = true;
        m_searchTimer->stop();
        m_searchToggle->setText("Поиск: пауза");
        setStatus("Поиск приостановлен. Текущий фильтр сохранён.");
        return;
    }

    m_searchConnection = connect(m_search.data(), &QLineEdit::textChanged, this, [this]() {
        m_searchTimer->start();
    });
    m_searchPaused = false;
    m_searchToggle->setText("Поиск: включён");
    applySearch();
}

void MainWindow::toggleSearchPolicy()
{
    if (m_search.isNull()) {
        setStatus("Поле поиска недоступно.");
        return;
    }

    m_searchExpands = !m_searchExpands;
    const QSizePolicy::Policy horizontalPolicy =
        m_searchExpands ? QSizePolicy::Expanding : QSizePolicy::Fixed;
    m_search->setSizePolicy(horizontalPolicy, QSizePolicy::Fixed);
    m_search->updateGeometry();
    if (!m_rootLayout.isNull()) {
        m_rootLayout->activate();
    }

    m_policyToggle->setText(m_searchExpands ? "Поле: растёт" : "Поле: фикс.");
    setStatus(m_searchExpands
                  ? "Поле поиска растягивается по ширине окна."
                  : "Поле поиска сохраняет компактную ширину.");
}

void MainWindow::toggleLayoutDensity()
{
    m_compactLayout = !m_compactLayout;
    const int outerMargin = m_compactLayout ? 12 : 24;
    const int panelMargin = m_compactLayout ? 8 : 16;
    const int spacing = m_compactLayout ? 8 : 16;

    if (!m_rootLayout.isNull()) {
        m_rootLayout->setContentsMargins(
            outerMargin, outerMargin, outerMargin, outerMargin);
        m_rootLayout->setSpacing(spacing);
    }
    if (!m_panelLayout.isNull()) {
        m_panelLayout->setContentsMargins(
            panelMargin, panelMargin, panelMargin, panelMargin);
        m_panelLayout->setSpacing(spacing);
    }
    if (!m_searchForm.isNull()) {
        m_searchForm->setVerticalSpacing(spacing);
    }

    m_densityToggle->setText(
        m_compactLayout ? "Отступы: компактные" : "Отступы: свободные");
    setStatus(m_compactLayout
                  ? "Включены компактные отступы."
                  : "Увеличены отступы между элементами.");
}

void MainWindow::dumpLayoutDiagnostics()
{
    qDebug() << "[LAYOUT] MainWindow size:" << size();

    if (!m_search.isNull()) {
        const QSizePolicy policy = m_search->sizePolicy();
        qDebug() << "[LAYOUT] Search size:" << m_search->size()
                 << "sizeHint:" << m_search->sizeHint()
                 << "minimumSizeHint:" << m_search->minimumSizeHint()
                 << "policy:" << policyName(policy.horizontalPolicy())
                 << "/" << policyName(policy.verticalPolicy());
    } else {
        qDebug() << "[LAYOUT] Search field is unavailable";
    }

    if (!m_panel.isNull()) {
        const QSizePolicy policy = m_panel->sizePolicy();
        qDebug() << "[LAYOUT] Entries panel size:" << m_panel->size()
                 << "sizeHint:" << m_panel->sizeHint()
                 << "minimumSizeHint:" << m_panel->minimumSizeHint()
                 << "policy:" << policyName(policy.horizontalPolicy())
                 << "/" << policyName(policy.verticalPolicy());
    } else {
        qDebug() << "[LAYOUT] Entries panel has been deleted";
    }
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    qDebug() << "[RESIZE] MainWindow:" << event->size();
}

void MainWindow::moveEntryWidget()
{
    if (m_movable.isNull()) {
        setStatus("Перемещаемая запись уже уничтожена.");
        return;
    }
    if (m_panel.isNull()) {
        setStatus("Панель уже удалена. Вернуть запись в неё невозможно.");
        return;
    }

    if (m_movable->parentWidget() == m_panel.data()) {
        if (!m_panelLayout.isNull()) {
            m_panelLayout->removeWidget(m_movable.data());
        }
        m_movable->setParent(this);
        if (!m_rootLayout.isNull()) {
            m_rootLayout->addWidget(m_movable.data());
        }
        m_movable->setText("Демо владения: vk.com (вне панели)");
        setStatus("setParent(this) сделал главное окно новым владельцем. "
                  "Панель больше не удалит эту запись автоматически.");
    } else {
        if (!m_rootLayout.isNull()) {
            m_rootLayout->removeWidget(m_movable.data());
        }
        m_movable->setParent(m_panel.data());
        if (!m_panelLayout.isNull()) {
            m_panelLayout->addWidget(m_movable.data());
        }
        m_movable->setText("Демо владения: vk.com (в панели)");
        setStatus("Запись снова стала ребёнком панели. "
                  "Теперь она будет удалена вместе с панелью.");
    }
    m_movable->show();
    if (!m_searchPaused) {
        m_searchTimer->start();
    }
    qDebug() << "[SET_PARENT] Новый владелец записи:"
             << m_movable->parentWidget()->objectName();
}

void MainWindow::deletePanel()
{
    if (m_panel.isNull()) {
        setStatus("Панель уже удалена.");
        return;
    }

    if (!m_movable.isNull() && m_movable->parentWidget() == m_panel.data()) {
        setStatus("Панель будет удалена. Перемещаемая запись является её ребёнком, "
                  "поэтому будет уничтожена автоматически.");
    } else {
        setStatus("Панель будет удалена. Перемещаемая запись не является её ребёнком, "
                  "поэтому останется жива.");
    }

    if (!m_deleteButton.isNull()) m_deleteButton->setEnabled(false);
    if (!m_moveButton.isNull())   m_moveButton->setEnabled(false);

    qDebug() << "[DELETE_LATER] Запрошено удаление панели:"
             << m_panel->objectName();
    m_panel->deleteLater();
}

void MainWindow::demoDetaching()
{
    LogPanel *tempOwner = new LogPanel("TempOwner", this);
    tempOwner->hide();

    new LogLabel("Ребёнок TempOwner", tempOwner);
    LogLabel *detachedChild = new LogLabel("Отвязанный ребёнок TempOwner", tempOwner);

    qDebug() << "[DEMO] Количество детей tempOwner до detach:"
             << tempOwner->children().count();

    detachedChild->setParent(nullptr);

    qDebug() << "[DEMO] Количество детей tempOwner после detach:"
             << tempOwner->children().count();

    setStatus("Демо: одна метка осталась ребёнком TempOwner, "
              "другая отвязана через setParent(nullptr). "
              "При удалении TempOwner автоматическое удаление применится только к первой.");

    tempOwner->deleteLater();
    detachedChild->deleteLater();   
}

QString MainWindow::lab10DataDirectory() const
{
    const QString directory =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(directory);
    return directory;
}

QString MainWindow::lab10DefaultJsonPath() const
{
    return QDir(lab10DataDirectory()).filePath("credentials.json");
}

QString MainWindow::lab10CurrentPath() const
{
    if (!m_lab10Tree)
        return {};
    const QModelIndex index = m_lab10Tree->currentIndex();
    if (!index.isValid())
        return m_lab10Model ? m_lab10Model->rootPath() : QString();
    return m_lab10Model->filePath(index);
}

void MainWindow::lab10Log(const QString &text)
{
    setStatus(text);
    qDebug().noquote() << text;
}

void MainWindow::lab10Warn(const QString &text)
{
    lab10Log("[ЛБ10] " + text);
    QMessageBox::warning(this, "Лабораторная №10", text);
}

void MainWindow::lab10WatchDirectory(const QString &path)
{
    if (!m_lab10Watcher || path.isEmpty() || path == m_lab10WatchedDirectory)
        return;
    if (!m_lab10WatchedDirectory.isEmpty())
        m_lab10Watcher->removePath(m_lab10WatchedDirectory);
    m_lab10WatchedDirectory.clear();
    if (QDir(path).exists() && m_lab10Watcher->addPath(path))
        m_lab10WatchedDirectory = path;
}

void MainWindow::lab10RefreshMetadata()
{
    if (!m_lab10Metadata)
        return;
    const QString path = lab10CurrentPath();
    if (path.isEmpty())
        return;
    const QFileInfo info(path);
    QString text =
        QString("Имя: %1\nПуть: %2\nТип: %3\nРазмер: %4\n"
                "Изменён: %5\nСоздан: %6\n"
                "Права: чтение %7, запись %8, исполнение %9\n")
            .arg(info.fileName())
            .arg(info.absoluteFilePath())
            .arg(info.isDir() ? "каталог" : info.isSymLink() ? "ссылка" : "файл")
            .arg(QLocale().formattedDataSize(info.size()))
            .arg(info.lastModified().toString(Qt::ISODate))
            .arg(info.birthTime().toString(Qt::ISODate))
            .arg(info.isReadable() ? "да" : "нет")
            .arg(info.isWritable() ? "да" : "нет")
            .arg(info.isExecutable() ? "да" : "нет");
    if (info.isDir())
        text += QString("Элементов в каталоге: %1\n")
                    .arg(QDir(path).entryList(QDir::NoDotAndDotDot).count());
    const QStorageInfo storage(path);
    if (storage.isValid())
        text += QString("Свободно на томе: %1\n")
                    .arg(QLocale().formattedDataSize(storage.bytesAvailable()));
    m_lab10Metadata->setPlainText(text);
    lab10WatchDirectory(info.isDir() ? path : info.absolutePath());
}

void MainWindow::lab10ChooseRoot()
{
    const QString directory = QFileDialog::getExistingDirectory(
        this, "Выберите корень файлового дерева", QDir::homePath());
    if (directory.isEmpty())
        return;
    m_lab10Model->setRootPath(directory);
    m_lab10Tree->setRootIndex(m_lab10Model->index(directory));
    lab10Log("[ЛБ10] Корень изменён: " + directory);
}

void MainWindow::lab10CreateDirectory()
{
    const QFileInfo info(lab10CurrentPath());
    const QString base = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, "Новый каталог", "Имя каталога:", QLineEdit::Normal, QString(), &ok);
    if (!ok || name.isEmpty())
        return;
    QDir directory(base);
    if (directory.exists(name)) {
        lab10Warn("Каталог уже существует: " + directory.filePath(name));
        return;
    }
    if (!directory.mkpath(name)) {
        lab10Warn("Не удалось создать каталог.");
        return;
    }
    lab10Log("[ЛБ10] Создан каталог: " + directory.filePath(name));
}

void MainWindow::lab10Copy()
{
    const QString source = lab10CurrentPath();
    const QFileInfo info(source);
    if (!info.exists()) {
        lab10Warn("Файл не найден: " + source);
        return;
    }
    if (info.isDir()) {
        lab10Warn("Копирование каталогов в этой интеграции не поддерживается.");
        return;
    }
    const QString target = QFileDialog::getSaveFileName(
        this, "Куда скопировать", QDir::homePath() + "/" + info.fileName());
    if (target.isEmpty())
        return;
    const QStorageInfo storage(QFileInfo(target).absolutePath());
    if (storage.isValid() && storage.bytesAvailable() < info.size()) {
        lab10Warn("На диске назначения недостаточно места.");
        return;
    }
    if (QFile::exists(target)) {
        if (QMessageBox::question(this, "Перезапись",
                                  "Файл назначения существует. Перезаписать?",
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No) != QMessageBox::Yes)
            return;
        if (!QFile::remove(target)) {
            lab10Warn("Не удалось удалить существующий файл назначения.");
            return;
        }
    }
    if (!QFile::copy(source, target)) {
        lab10Warn("Копирование не выполнено: проверьте права и свободное место.");
        return;
    }
    lab10Log("[ЛБ10] Скопировано: " + source + " -> " + target);
}

void MainWindow::lab10Rename()
{
    const QFileInfo info(lab10CurrentPath());
    if (!info.exists()) {
        lab10Warn("Объект не найден.");
        return;
    }
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, "Переименование", "Новое имя:", QLineEdit::Normal,
        info.fileName(), &ok);
    if (!ok || name.isEmpty() || name == info.fileName())
        return;
    const QString target = QDir(info.absolutePath()).filePath(name);
    if (QFile::exists(target)) {
        lab10Warn("Имя занято: " + target);
        return;
    }
    if (!QFile::rename(info.absoluteFilePath(), target))
        lab10Warn("Переименование не выполнено.");
    else
        lab10Log("[ЛБ10] Переименовано: " + info.absoluteFilePath() + " -> " + target);
}

void MainWindow::lab10Delete()
{
    const QString path = lab10CurrentPath();
    const QFileInfo info(path);
    if (!info.exists()) {
        lab10Warn("Объект не найден: " + path);
        return;
    }
    const QString question = info.isDir()
        ? "Удалить каталог со всем содержимым?\n" + path
        : "Удалить файл?\n" + path;
    if (QMessageBox::question(this, "Удаление", question,
                               QMessageBox::Yes | QMessageBox::No,
                               QMessageBox::No) != QMessageBox::Yes)
        return;
    const bool removed = info.isDir()
        ? QDir(path).removeRecursively()
        : QFile(path).remove();
    if (!removed)
        lab10Warn("Удаление не выполнено.");
    else
        lab10Log("[ЛБ10] Удалено: " + path);
    lab10RefreshMetadata();
}

void MainWindow::lab10ContextMenu(const QPoint &pos)
{
    const QModelIndex index = m_lab10Tree->indexAt(pos);
    if (index.isValid())
        m_lab10Tree->setCurrentIndex(index);
    QMenu menu(this);
    QAction *copyAction = menu.addAction("Копировать...");
    QAction *renameAction = menu.addAction("Переименовать...");
    QAction *deleteAction = menu.addAction("Удалить");
    menu.addSeparator();
    QAction *mkdirAction = menu.addAction("Создать папку...");
    QAction *propertiesAction = menu.addAction("Свойства");
    copyAction->setEnabled(index.isValid());
    renameAction->setEnabled(index.isValid());
    deleteAction->setEnabled(index.isValid());
    QAction *chosen = menu.exec(m_lab10Tree->viewport()->mapToGlobal(pos));
    if (!chosen)
        return;
    if (chosen == copyAction) lab10Copy();
    else if (chosen == renameAction) lab10Rename();
    else if (chosen == deleteAction) lab10Delete();
    else if (chosen == mkdirAction) lab10CreateDirectory();
    else if (chosen == propertiesAction) lab10RefreshMetadata();
}

void MainWindow::lab10PreviewText()
{
    const QString path = lab10CurrentPath();
    QFileInfo info(path);
    if (!info.isFile()) {
        lab10Warn("Выберите файл для текстового просмотра.");
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        lab10Warn("Не удалось открыть файл: " + file.errorString());
        return;
    }
    QTextStream input(&file);
    input.setEncoding(QStringConverter::Utf8);
    QString text;
    int lines = 0;
    while (!input.atEnd() && lines < 100) {
        text += input.readLine() + '\n';
        ++lines;
    }
    m_lab10Metadata->setPlainText("Просмотр первых " + QString::number(lines)
                                  + " строк:\n" + path + "\n\n" + text);
    lab10Log("[ЛБ10] Прочитано текстовых строк: " + QString::number(lines));
}

bool MainWindow::lab10SaveCredentialsJson(const QString &path, QString *error)
{
    QJsonArray array;
    if (!m_credentialsModel.isNull()) {
        for (int row = 0; row < m_credentialsModel->rowCount(); ++row)
            array.append(m_credentialsModel->index(row, 0).data(Qt::EditRole).toString());
    }
    QJsonObject root;
    root["formatVersion"] = 1;
    root["savedAt"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    root["credentials"] = array;

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = "Не удалось открыть JSON: " + file.errorString();
        return false;
    }
    const QByteArray bytes = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        if (error) *error = "Не удалось записать JSON: " + file.errorString();
        return false;
    }
    if (!file.commit()) {
        if (error) *error = "Не удалось атомарно сохранить JSON: " + file.errorString();
        return false;
    }
    return true;
}

bool MainWindow::lab10LoadCredentialsJson(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.exists()) {
        if (error) *error = "Файл проекта не найден: " + path;
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = "Не удалось открыть JSON: " + file.errorString();
        return false;
    }
    QJsonParseError parseError{};
    const QJsonDocument document =
        QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error) *error = "Ошибка разбора JSON: " + parseError.errorString();
        return false;
    }
    if (!document.isObject()) {
        if (error) *error = "JSON верхнего уровня должен быть объектом";
        return false;
    }
    const QJsonObject root = document.object();
    if (root.value("formatVersion").toInt() != 1) {
        if (error) *error = "Неподдерживаемая версия JSON";
        return false;
    }
    if (!root.value("credentials").isArray()) {
        if (error) *error = "Поле credentials повреждено";
        return false;
    }
    QStringList loaded;
    const QJsonArray array = root.value("credentials").toArray();
    for (const QJsonValue &value : array) {
        if (!value.isString()) {
            if (error) *error = "Повреждён элемент credentials";
            return false;
        }
        loaded.append(value.toString());
    }
    m_credentialsModel->setStringList(loaded);
    return true;
}

void MainWindow::lab10SaveJson()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Сохранить JSON записей", lab10DefaultJsonPath(),
        "JSON (*.json)");
    if (path.isEmpty())
        return;
    QString error;
    if (!lab10SaveCredentialsJson(path, &error)) lab10Warn(error);
    else lab10Log("[ЛБ10] JSON сохранён: " + path);
}

void MainWindow::lab10LoadJson()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Загрузить JSON записей", lab10DataDirectory(),
        "JSON (*.json)");
    if (path.isEmpty())
        return;
    QString error;
    if (!lab10LoadCredentialsJson(path, &error)) lab10Warn(error);
    else lab10Log("[ЛБ10] JSON загружен: " + path);
}

bool MainWindow::lab10ExportCredentialsText(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (error) *error = "Не удалось открыть TXT: " + file.errorString();
        return false;
    }
    QTextStream output(&file);
    output.setEncoding(QStringConverter::Utf8);
    output << "# PasswordManager credentials export v1\n";
    if (!m_credentialsModel.isNull()) {
        for (int row = 0; row < m_credentialsModel->rowCount(); ++row)
            output << m_credentialsModel->index(row, 0).data(Qt::EditRole).toString()
                   << '\n';
    }
    output.flush();
    if (file.error() != QFile::NoError) {
        if (error) *error = "Ошибка записи TXT: " + file.errorString();
        return false;
    }
    return true;
}

bool MainWindow::lab10ImportCredentialsText(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        if (error) *error = "Не удалось открыть TXT: " + file.errorString();
        return false;
    }
    QTextStream input(&file);
    input.setEncoding(QStringConverter::Utf8);
    QStringList loaded;
    while (!input.atEnd()) {
        const QString line = input.readLine().trimmed();
        if (!line.isEmpty() && !line.startsWith('#'))
            loaded.append(line);
    }
    m_credentialsModel->setStringList(loaded);
    return true;
}

void MainWindow::lab10ExportText()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Экспорт в TXT", lab10DataDirectory() + "/credentials.txt",
        "Текст (*.txt)");
    if (path.isEmpty())
        return;
    QString error;
    if (!lab10ExportCredentialsText(path, &error)) lab10Warn(error);
    else lab10Log("[ЛБ10] TXT экспортирован: " + path);
}

void MainWindow::lab10ImportText()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Импорт из TXT", lab10DataDirectory(),
        "Текст (*.txt)");
    if (path.isEmpty())
        return;
    QString error;
    if (!lab10ImportCredentialsText(path, &error)) lab10Warn(error);
    else lab10Log("[ЛБ10] TXT импортирован: " + path);
}

bool MainWindow::lab10ExportCredentialsBinary(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = "Не удалось открыть BIN: " + file.errorString();
        return false;
    }
    QDataStream output(&file);
    output.setVersion(QDataStream::Qt_6_0);
    output << quint32(0x504D4431) << quint32(1)
           << qint32(m_credentialsModel.isNull() ? 0 : m_credentialsModel->rowCount());
    if (!m_credentialsModel.isNull()) {
        for (int row = 0; row < m_credentialsModel->rowCount(); ++row)
            output << m_credentialsModel->index(row, 0).data(Qt::EditRole).toString();
    }
    if (file.error() != QFile::NoError) {
        if (error) *error = "Ошибка записи BIN: " + file.errorString();
        return false;
    }
    return true;
}

bool MainWindow::lab10ImportCredentialsBinary(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = "Не удалось открыть BIN: " + file.errorString();
        return false;
    }
    QDataStream input(&file);
    input.setVersion(QDataStream::Qt_6_0);
    quint32 magic = 0;
    quint32 version = 0;
    qint32 count = 0;
    input >> magic >> version >> count;
    if (magic != quint32(0x504D4431)) {
        if (error) *error = "Это не файл формата PasswordManager";
        return false;
    }
    if (version != 1) {
        if (error) *error = "Неподдерживаемая версия бинарного формата";
        return false;
    }
    if (count < 0 || count > 1000000) {
        if (error) *error = "Некорректное количество записей";
        return false;
    }
    QStringList loaded;
    for (qint32 i = 0; i < count; ++i) {
        QString value;
        input >> value;
        loaded.append(value);
    }
    if (input.status() != QDataStream::Ok) {
        if (error) *error = "Бинарный файл повреждён или обрезан";
        return false;
    }
    m_credentialsModel->setStringList(loaded);
    return true;
}

void MainWindow::lab10ExportBinary()
{
    const QString path = QFileDialog::getSaveFileName(
        this, "Экспорт в BIN", lab10DataDirectory() + "/credentials.fmd",
        "Данные PasswordManager (*.fmd)");
    if (path.isEmpty())
        return;
    QString error;
    if (!lab10ExportCredentialsBinary(path, &error)) lab10Warn(error);
    else lab10Log("[ЛБ10] BIN экспортирован: " + path);
}

void MainWindow::lab10ImportBinary()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Импорт BIN", lab10DataDirectory(),
        "Данные PasswordManager (*.fmd);;Все файлы (*)");
    if (path.isEmpty())
        return;
    QString error;
    if (!lab10ImportCredentialsBinary(path, &error)) lab10Warn(error);
    else lab10Log("[ЛБ10] BIN импортирован: " + path);
}

void MainWindow::lab10DirectoryChanged(const QString &path)
{
    lab10Log("[ЛБ10] Каталог изменён извне: " + path);
    lab10RefreshMetadata();
    if (!m_lab10Watcher->directories().contains(path) && QDir(path).exists())
        m_lab10Watcher->addPath(path);
}

void MainWindow::lab10WatchedFileChanged(const QString &path)
{
    lab10Log("[ЛБ10] Файл изменён извне: " + path);
    if (QFile::exists(path) && !m_lab10Watcher->files().contains(path))
        m_lab10Watcher->addPath(path);
}
