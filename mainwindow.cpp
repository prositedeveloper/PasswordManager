#include "mainwindow.h"
#include "credential_delegate.h"
#include "drawingcanvas.h"
#include "animationwidgets.h"
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QParallelAnimationGroup>
#include <QPauseAnimation>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDebug>
#include <QCheckBox>
#include <QComboBox>
#include <QDropEvent>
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

    auto *drawingRow = new QHBoxLayout;
    m_drawingLineButton = new LogButton("Холст: линия", this);
    m_drawingRectButton = new LogButton("Холст: прямоугольник", this);
    m_drawingEllipseButton = new LogButton("Холст: эллипс", this);
    for (LogButton *button : {m_drawingLineButton.data(),
                              m_drawingRectButton.data(),
                              m_drawingEllipseButton.data()}) {
        button->setCheckable(true);
    }
    m_drawingLineButton->setChecked(true);
    drawingRow->addWidget(m_drawingLineButton.data());
    drawingRow->addWidget(m_drawingRectButton.data());
    drawingRow->addWidget(m_drawingEllipseButton.data());

    m_drawingColorCombo = new QComboBox(this);
    m_drawingColorCombo->addItem("Чёрный", QColor(Qt::black));
    m_drawingColorCombo->addItem("Красный", QColor("#e74c3c"));
    m_drawingColorCombo->addItem("Зелёный", QColor("#2ecc71"));
    m_drawingColorCombo->addItem("Синий", QColor("#3498db"));
    m_drawingColorCombo->setToolTip("Цвет контура и полупрозрачной заливки");
    drawingRow->addWidget(m_drawingColorCombo.data());

    m_drawingAntialiasing = new QCheckBox("Сглаживание", this);
    m_drawingAntialiasing->setChecked(true);
    drawingRow->addWidget(m_drawingAntialiasing.data());

    m_drawingClearButton = new LogButton("Очистить холст", this);
    drawingRow->addStretch();
    drawingRow->addWidget(m_drawingClearButton.data());
    m_rootLayout->addLayout(drawingRow);

    m_drawingCanvas = new DrawingCanvas(this);
    m_drawingCanvas->setMinimumHeight(240);
    m_rootLayout->addWidget(m_drawingCanvas.data(), 1);

    connect(m_drawingLineButton.data(), &QPushButton::clicked,
            this, &MainWindow::selectDrawingLine);
    connect(m_drawingRectButton.data(), &QPushButton::clicked,
            this, &MainWindow::selectDrawingRect);
    connect(m_drawingEllipseButton.data(), &QPushButton::clicked,
            this, &MainWindow::selectDrawingEllipse);
    connect(m_drawingColorCombo.data(),
            qOverload<int>(&QComboBox::currentIndexChanged),
            this, &MainWindow::selectDrawingColor);
    connect(m_drawingAntialiasing.data(), &QCheckBox::toggled,
            this, &MainWindow::toggleDrawingAntialiasing);
    connect(m_drawingClearButton.data(), &QPushButton::clicked,
            this, &MainWindow::clearDrawingCanvas);
    connect(m_drawingCanvas.data(), &DrawingCanvas::shapesChanged,
            this, &MainWindow::refreshDrawingStatus);

    auto *lab8Row = new QHBoxLayout;
    m_lab8SpinnerButton = new LogButton("ЛБ8: спиннер", this);
    m_lab8GeometryButton = new LogButton("ЛБ8: анимация блока", this);
    m_lab8GroupButton = new LogButton("ЛБ8: параллель+последовательность", this);
    m_lab8NotificationButton = new LogButton("ЛБ8: уведомление", this);
    m_lab8Easing = new QComboBox(this);
    m_lab8Easing->addItems({"Linear", "InOutQuad", "OutBounce", "OutElastic"});
    m_lab8Easing->setCurrentIndex(1);

    lab8Row->addWidget(m_lab8SpinnerButton.data());
    lab8Row->addWidget(m_lab8GeometryButton.data());
    lab8Row->addWidget(m_lab8Easing.data());
    lab8Row->addWidget(m_lab8GroupButton.data());
    lab8Row->addWidget(m_lab8NotificationButton.data());
    m_rootLayout->addLayout(lab8Row);

    m_lab8AnimationBox = new QWidget(this);
    m_lab8AnimationBox->setStyleSheet(
        "background:#e67e22; border-radius:8px;");
    m_lab8AnimationBox->setGeometry(width() - 130, height() - 170, 110, 110);
    m_lab8AnimationBox->raise();

    m_lab8Spinner = new LoadingSpinner(m_lab8AnimationBox.data());
    m_lab8Spinner->move(19, 19);

    m_lab8Notification = new QLabel(this);
    m_lab8Notification->setText("ЛБ8: сохранение выполнено");
    m_lab8Notification->setStyleSheet(
        "color:white; background:#34495e; border-radius:8px; padding:10px;");
    m_lab8Notification->setWordWrap(true);
    m_lab8Notification->adjustSize();
    m_lab8NotificationOpacity =
        new QGraphicsOpacityEffect(m_lab8Notification.data());
    m_lab8NotificationOpacity->setOpacity(0.0);
    m_lab8Notification->setGraphicsEffect(m_lab8NotificationOpacity.data());
    m_lab8Notification->resize(260, 52);
    m_lab8Notification->hide();

    m_lab8NotificationGroup =
        new QSequentialAnimationGroup(m_lab8Notification.data());
    connect(m_lab8Notification.data(), &QObject::destroyed,
            m_lab8NotificationGroup.data(), &QObject::deleteLater);

    connect(m_lab8SpinnerButton.data(), &QPushButton::clicked,
            this, &MainWindow::toggleLab8Spinner);
    connect(m_lab8GeometryButton.data(), &QPushButton::clicked,
            this, &MainWindow::animateLab8Box);
    connect(m_lab8GroupButton.data(), &QPushButton::clicked,
            this, &MainWindow::runLab8Group);
    connect(m_lab8NotificationButton.data(), &QPushButton::clicked,
            this, &MainWindow::showLab8Notification);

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

QEasingCurve MainWindow::selectedLab8Easing() const
{
    switch (m_lab8Easing.isNull() ? 0 : m_lab8Easing->currentIndex()) {
    case 0:
        return QEasingCurve(QEasingCurve::Linear);
    case 2:
        return QEasingCurve(QEasingCurve::OutBounce);
    case 3:
        return QEasingCurve(QEasingCurve::OutElastic);
    default:
        return QEasingCurve(QEasingCurve::InOutQuad);
    }
}

void MainWindow::toggleLab8Spinner()
{
    if (m_lab8Spinner.isNull())
        return;

    if (m_lab8Spinner->isRunning()) {
        m_lab8Spinner->stop();
        m_lab8Spinner->fadeOut();
        m_lab8SpinnerButton->setText("ЛБ8: спиннер");
        setStatus("ЛБ8: спиннер остановлен и плавно исчезает.");
    } else {
        m_lab8Spinner->start();
        m_lab8Spinner->fadeIn();
        m_lab8SpinnerButton->setText("ЛБ8: стоп");
        setStatus("ЛБ8: спиннер вращается через пользовательское свойство angle.");
    }
}

void MainWindow::animateLab8Box()
{
    if (m_lab8AnimationBox.isNull())
        return;

    m_lab8BoxAlternate = !m_lab8BoxAlternate;
    QRect from = m_lab8AnimationBox->geometry();
    QRect to = m_lab8BoxAlternate
        ? QRect(width() - 260, 190, 110, 110)
        : QRect(width() - 130, height() - 170, 110, 110);

    auto *animation = new QPropertyAnimation(
        m_lab8AnimationBox.data(), "geometry", this);
    animation->setDuration(900);
    animation->setStartValue(from);
    animation->setEndValue(to);
    animation->setEasingCurve(selectedLab8Easing());
    animation->start(QAbstractAnimation::DeleteWhenStopped);

    setStatus(QString("ЛБ8: анимировано свойство geometry с кривой %1.")
                  .arg(m_lab8Easing.isNull()
                           ? QString("InOutQuad")
                           : m_lab8Easing->currentText()));
}

void MainWindow::runLab8Group()
{
    if (m_lab8AnimationBox.isNull())
        return;

    auto *sequence = new QSequentialAnimationGroup(this);

    auto *parallelForward = new QParallelAnimationGroup(sequence);
    auto *positionForward =
        new QPropertyAnimation(m_lab8AnimationBox.data(), "pos");
    positionForward->setDuration(700);
    positionForward->setStartValue(m_lab8AnimationBox->pos());
    positionForward->setEndValue(QPoint(width() - 270, 210));
    positionForward->setEasingCurve(QEasingCurve::InOutQuad);
    auto *sizeForward =
        new QPropertyAnimation(m_lab8AnimationBox.data(), "size");
    sizeForward->setDuration(700);
    sizeForward->setStartValue(m_lab8AnimationBox->size());
    sizeForward->setEndValue(QSize(140, 140));
    sizeForward->setEasingCurve(QEasingCurve::InOutQuad);
    parallelForward->addAnimation(positionForward);
    parallelForward->addAnimation(sizeForward);

    auto *pause = new QPauseAnimation(450);

    auto *parallelBack = new QParallelAnimationGroup(sequence);
    auto *positionBack =
        new QPropertyAnimation(m_lab8AnimationBox.data(), "pos");
    positionBack->setDuration(700);
    positionBack->setStartValue(QPoint(width() - 270, 210));
    positionBack->setEndValue(QPoint(width() - 130, height() - 170));
    positionBack->setEasingCurve(QEasingCurve::OutCubic);
    auto *sizeBack =
        new QPropertyAnimation(m_lab8AnimationBox.data(), "size");
    sizeBack->setDuration(700);
    sizeBack->setStartValue(QSize(140, 140));
    sizeBack->setEndValue(QSize(110, 110));
    sizeBack->setEasingCurve(QEasingCurve::OutCubic);
    parallelBack->addAnimation(positionBack);
    parallelBack->addAnimation(sizeBack);

    sequence->addAnimation(parallelForward);
    sequence->addAnimation(pause);
    sequence->addAnimation(parallelBack);
    connect(sequence, &QSequentialAnimationGroup::finished, this, [this]() {
        setStatus("ЛБ8: цепочка параллельных анимаций завершена.");
    });
    sequence->start(QAbstractAnimation::DeleteWhenStopped);
    setStatus("ЛБ8: параллельный выезд блока, пауза и обратное движение.");
}

void MainWindow::showLab8Notification()
{
    if (m_lab8Notification.isNull() || m_lab8NotificationGroup.isNull()
        || m_lab8NotificationOpacity.isNull())
        return;

    const QRect target(width() - 280, 30, 260, 52);
    const QRect offscreen(width(), 30, 260, 52);

    m_lab8Notification->setGeometry(offscreen);
    m_lab8NotificationOpacity->setOpacity(1.0);
    m_lab8Notification->raise();
    m_lab8Notification->show();

    m_lab8NotificationGroup->clear();
    auto *slide = new QPropertyAnimation(
        m_lab8Notification.data(), "geometry");
    slide->setDuration(400);
    slide->setStartValue(offscreen);
    slide->setEndValue(target);
    slide->setEasingCurve(QEasingCurve::OutCubic);

    auto *pause = new QPauseAnimation(1200);

    auto *fade = new QPropertyAnimation(
        m_lab8NotificationOpacity.data(), "opacity");
    fade->setDuration(350);
    fade->setStartValue(1.0);
    fade->setEndValue(0.0);
    fade->setEasingCurve(QEasingCurve::InQuad);

    m_lab8NotificationGroup->addAnimation(slide);
    m_lab8NotificationGroup->addAnimation(pause);
    m_lab8NotificationGroup->addAnimation(fade);
    connect(m_lab8NotificationGroup.data(),
            &QSequentialAnimationGroup::finished,
            m_lab8Notification.data(),
            [this]() {
                m_lab8Notification->hide();
                setStatus("ЛБ8: уведомление завершило выезд, паузу и fade-out.");
            });
    m_lab8NotificationGroup->start();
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

void MainWindow::selectDrawingLine()
{
    if (m_drawingCanvas.isNull())
        return;
    m_drawingCanvas->setTool(DrawingTool::Line);
    m_drawingLineButton->setChecked(true);
    m_drawingRectButton->setChecked(false);
    m_drawingEllipseButton->setChecked(false);
    setStatus("Холст: выбран инструмент «Линия».");
}

void MainWindow::selectDrawingRect()
{
    if (m_drawingCanvas.isNull())
        return;
    m_drawingCanvas->setTool(DrawingTool::Rect);
    m_drawingLineButton->setChecked(false);
    m_drawingRectButton->setChecked(true);
    m_drawingEllipseButton->setChecked(false);
    setStatus("Холст: выбран инструмент «Прямоугольник».");
}

void MainWindow::selectDrawingEllipse()
{
    if (m_drawingCanvas.isNull())
        return;
    m_drawingCanvas->setTool(DrawingTool::Ellipse);
    m_drawingLineButton->setChecked(false);
    m_drawingRectButton->setChecked(false);
    m_drawingEllipseButton->setChecked(true);
    setStatus("Холст: выбран инструмент «Эллипс».");
}

void MainWindow::selectDrawingColor(int index)
{
    if (m_drawingCanvas.isNull() || m_drawingColorCombo.isNull())
        return;
    m_drawingCanvas->setColor(
        m_drawingColorCombo->itemData(index).value<QColor>());
}

void MainWindow::toggleDrawingAntialiasing(bool on)
{
    if (!m_drawingCanvas.isNull())
        m_drawingCanvas->setAntialiasing(on);
}

void MainWindow::clearDrawingCanvas()
{
    if (!m_drawingCanvas.isNull())
        m_drawingCanvas->clear();
}

void MainWindow::refreshDrawingStatus(int count)
{
    setStatus(QString("Холст обновлён: фигур — %1.")
                  .arg(count));
}