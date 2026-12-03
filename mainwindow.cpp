#include "mainwindow.h"
#include <QDebug>
#include <QHBoxLayout>
#include <QSizePolicy>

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

}

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setObjectName("MainWindow");
    setWindowTitle("Менеджер паролей — адаптивная компоновка Qt");
    resize(560, 680);
    setMinimumSize(440, 500);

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
    m_search->setPlaceholderText("Поиск по записям");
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

    auto *staticEntry = new LogButton("Запись: example@mail.com", m_panel.data());
    staticEntry->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_panelLayout->addWidget(staticEntry);
    m_searchEntries.append(staticEntry);

    m_movable = new LogButton("Запись: vk.com (в панели)", m_panel.data());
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

    setStatus("Готово. Все виджеты созданы с родителями. "
              "Центральная панель растёт вместе с окном.");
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
    int matchCount = 0;
    int entryCount = 0;

    for (const QPointer<LogButton> &entry : m_searchEntries) {
        if (entry.isNull()) {
            continue;
        }

        ++entryCount;
        const bool matches = entry->text().contains(query, Qt::CaseInsensitive);
        entry->setVisible(matches);
        if (matches) {
            ++matchCount;
        }
    }

    setStatus(QString("Поиск: найдено записей — %1 из %2.")
                  .arg(matchCount)
                  .arg(entryCount));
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
        m_movable->setText("Запись: vk.com (вне панели)");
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
        m_movable->setText("Запись: vk.com (в панели)");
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