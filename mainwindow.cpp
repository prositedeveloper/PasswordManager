#include "mainwindow.h"
#include <QDebug>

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
    setWindowTitle("Менеджер паролей — демо дерева объектов Qt");
    resize(560, 680);

    m_rootLayout = new QVBoxLayout(this);

    m_title = new LogLabel("Менеджер паролей: дерево объектов Qt", this);
    m_rootLayout->addWidget(m_title.data());

    m_search = new LogLineEdit(this);
    m_search->setPlaceholderText("Поиск по записям");
    m_rootLayout->addWidget(m_search.data());

    m_status = new LogLabel("Статус: приложение запущено", this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status.data());

    m_panel = new LogPanel("Группа: Соцсети", this);
    connect(m_panel.data(), &LogPanel::clicked, this, [this]() {
        setStatus("Панель получила событие mousePressEvent. "
                  "Сигнал clicked обработан главным окном.");
    });
    m_rootLayout->addWidget(m_panel.data());
    m_panel->setMinimumHeight(140);
    m_panelLayout = new QVBoxLayout(m_panel.data());

    auto *staticEntry = new LogButton("Запись: example@mail.com", m_panel.data());
    m_panelLayout->addWidget(staticEntry);
    m_searchEntries.append(staticEntry);

    m_movable = new LogButton("Запись: vk.com (в панели)", m_panel.data());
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

    m_searchToggle = new LogButton("Приостановить поиск", this);
    connect(m_searchToggle.data(), &QPushButton::clicked,
            this, &MainWindow::toggleSearch);
    m_rootLayout->addWidget(m_searchToggle.data());

    m_moveButton = new LogButton("Переместить запись: панель <-> окно", this);
    connect(m_moveButton.data(), &QPushButton::clicked,
            this, &MainWindow::moveEntryWidget);
    m_rootLayout->addWidget(m_moveButton.data());

    m_deleteButton = new LogButton("Удалить панель (deleteLater)", this);
    connect(m_deleteButton.data(), &QPushButton::clicked,
            this, &MainWindow::deletePanel);
    m_rootLayout->addWidget(m_deleteButton.data());

    LogButton *detachButton = new LogButton("Демо setParent(nullptr)", this);
    connect(detachButton, &QPushButton::clicked,
            this, &MainWindow::demoDetaching);
    m_rootLayout->addWidget(detachButton);

    m_rootLayout->addStretch();

    setStatus("Готово. Все виджеты созданы с родителями. "
              "Удаление родителя автоматически удалит детей.");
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
        m_searchToggle->setText("Возобновить поиск");
        setStatus("Поиск приостановлен. Текущий фильтр сохранён.");
        return;
    }

    m_searchConnection = connect(m_search.data(), &QLineEdit::textChanged, this, [this]() {
        m_searchTimer->start();
    });
    m_searchPaused = false;
    m_searchToggle->setText("Приостановить поиск");
    applySearch();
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