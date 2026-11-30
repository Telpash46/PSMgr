#include "MainWindow.h"

#include "AppVersion.h"
#include "Controls.h"
#include "Crypto.h"
#include "Icons.h"
#include "I18n.h"
#include "MaterialButton.h"
#include "Style.h"
#include "WinHello.h"

#include <QAbstractAnimation>
#include <QAction>
#include <functional>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QCoreApplication>
#include <QCursor>
#include <QDateTime>
#include <QPainter>
#include <QPixmap>
#include <QDialog>
#include <QEasingCurve>
#include <QDir>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QJsonDocument>
#include <QMap>
#include <QMenu>
#include <QMenuBar>
#include <QJsonObject>
#include <QJsonParseError>
#include <QKeySequence>
#include <QJsonValue>
#include <QKeyEvent>
#include <QLabel>
#include <QLine>
#include <QParallelAnimationGroup>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPersistentModelIndex>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QProgressDialog>
#include <QPropertyAnimation>
#include <QPauseAnimation>
#include <QPair>
#include <QPushButton>
#include <QRandomGenerator>
#include <QScrollArea>
#include <QSequentialAnimationGroup>
#include <QShortcut>
#include <QSize>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStandardPaths>
#include <QSplitter>
#include <QSplitterHandle>
#include <QStackedWidget>
#include <QStyle>
#include <QTextEdit>
#include <QtAlgorithms>
#include <QTableWidget>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QTableWidgetItem>
#include <QtConcurrent/QtConcurrent>
#include <QVariant>
#include <QVBoxLayout>

namespace {

QString T(const QString &key)
{
    return I18n::instance().t(key);
}

bool darkTheme()
{
    return QSettings().value(QStringLiteral("ui.theme")).toString()
           == QStringLiteral("dark");
}

bool isNumericPlaceholderGroup(const QString &group)
{
    if (group.isEmpty()) {
        return false;
    }
    for (QChar ch : group) {
        if (!ch.isDigit()) {
            return false;
        }
    }
    return true;
}

// Windows' native split cursor is quite large. Use a compact 14x14 arrow pair
// for the groups splitter and table header so resizing feels less heavy.
QCursor compactResizeCursor()
{
    QPixmap image(14, 14);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, false);

    auto drawArrows = [&painter](const QColor &color, int dx, int dy) {
        painter.setPen(QPen(color, 1));
        painter.drawLine(QLine(2 + dx, 7 + dy, 12 + dx, 7 + dy));
        painter.drawLine(QLine(4 + dx, 4 + dy, 1 + dx, 7 + dy));
        painter.drawLine(QLine(4 + dx, 10 + dy, 1 + dx, 7 + dy));
        painter.drawLine(QLine(10 + dx, 4 + dy, 13 + dx, 7 + dy));
        painter.drawLine(QLine(10 + dx, 10 + dy, 13 + dx, 7 + dy));
    };
    drawArrows(QColor(0, 0, 0, 170), 1, 1);
    drawArrows(Qt::white, 0, 0);
    return QCursor(image, 7, 7);
}

QLabel *newLabel(const QString &text, const char *objectName = nullptr,
                 QWidget *parent = nullptr)
{
    auto *label = new QLabel(text, parent);
    if (objectName) {
        label->setObjectName(QString::fromLatin1(objectName));
    }
    return label;
}

QPushButton *newButton(const QString &text,
                       const QString &objectName = QString(),
                       QWidget *parent = nullptr)
{
    auto *button = new MaterialButton(parent);
    button->setText(text);
    button->setMinimumWidth(0);
    if (!objectName.isEmpty()) {
        button->setObjectName(objectName);
    }
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

AdaptiveButtonRow *newButtonRow()
{
    return new AdaptiveButtonRow;
}

void addHeading(QVBoxLayout *layout, const QString &title,
                const QString &subtitle)
{
    auto *badge = newLabel(QString(), "appMark");
    badge->setPixmap(AppLogo::pixmap(24));
    layout->addWidget(badge, 0, Qt::AlignLeft);
    layout->addSpacing(12);
    layout->addWidget(newLabel(title, "headline"));
    auto *description = newLabel(subtitle, "subtitle");
    description->setWordWrap(true);
    layout->addWidget(description);
    layout->addSpacing(18);
}

QIcon uiIcon(UiIcons::Kind kind, const QString &theme, bool accent = false)
{
    return UiIcons::icon(kind, UiIcons::color(theme == QStringLiteral("dark"),
                                              accent));
}

void addSectionTitle(QVBoxLayout *layout, UiIcons::Kind kind,
                     const QString &theme, const QString &text)
{
    auto *row = new QHBoxLayout;
    auto *mark = newLabel(QString());
    mark->setPixmap(UiIcons::pixmap(kind, UiIcons::color(
                                            theme == QStringLiteral("dark"),
                                            true), 20));
    mark->setFixedSize(20, 20);
    row->addWidget(mark);
    row->addWidget(newLabel(text, "sectionTitle"));
    row->addStretch();
    layout->addLayout(row);
    layout->addSpacing(4);
}

bool modalDialogActive()
{
    return qobject_cast<QDialog *>(QApplication::activeModalWidget())
           != nullptr;
}

QLabel *addMessageLabel(QVBoxLayout *layout)
{
    // Styled as a Material 3 alert banner: state is applied by setPageMessage.
    auto *label = newLabel(QString(), "messageLabel");
    label->setProperty("state", QStringLiteral("info"));
    label->setWordWrap(true);
    label->setVisible(false);
    layout->addWidget(label);
    return label;
}

QVBoxLayout *dialogForm(QDialog *dialog, const QString &title, int width)
{
    dialog->setObjectName(QStringLiteral("dialogCard"));
    dialog->setMinimumWidth(width);

    auto *outer = new QVBoxLayout(dialog);
    outer->setContentsMargins(16, 16, 16, 16);

    auto *card = new QFrame(dialog);
    card->setObjectName(QStringLiteral("dialogCard"));
    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(32, 28, 32, 32);
    form->setSpacing(14);

    auto *badge = newLabel(QString(), "appMark");
    badge->setPixmap(AppLogo::pixmap(28));
    form->addWidget(badge, 0, Qt::AlignLeft);
    form->addSpacing(12);
    form->addWidget(newLabel(title, "headline"));
    form->addSpacing(8);

    outer->addWidget(card);
    return form;
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent),
      m_api(this),
      m_store(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                 + QStringLiteral("/vault.sqlite"), this)
{
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));

    loadSettings();
    MaterialButton::setRipplesEnabled(m_animationsEnabled);

    setWindowFlags(Qt::Window);
    setWindowTitle(T("app.title"));
    setWindowIcon(AppLogo::icon());
    setMinimumSize(900, 620);
    resize(1060, 720);
    applyTheme();

    QString dbError;
    const bool dbOk = m_store.open(&dbError);
    if (dbOk) {
        AccountMeta saved;
        if (m_store.loadAccount(&saved, &dbError)) {
            m_accountId = saved.accountId;
            m_meta = saved;
        }
    }
    // The account id is also kept in QSettings so a device always remembers
    // which vault it holds, even if a database repair is needed later.
    if (m_accountId.isEmpty()) {
        const QString remembered =
            m_settings.value(QStringLiteral("device.accountId")).toString();
        if (!remembered.isEmpty() && dbOk) {
            AccountMeta saved;
            if (m_store.loadAccount(&saved, &dbError)
                && saved.accountId == remembered) {
                m_accountId = saved.accountId;
                m_meta = saved;
            }
        }
    }
    rememberDeviceAccount();

    buildUi();

    connect(&I18n::instance(), &I18n::languageChanged,
            this, &MainWindow::onLanguageChanged);
    connect(&m_update, &UpdateManager::checkFinished,
            this, &MainWindow::onUpdateCheckFinished);
    connect(&m_update, &UpdateManager::progress,
            this, &MainWindow::onUpdateProgress);
    connect(&m_update, &UpdateManager::installPrepared,
            this, &MainWindow::onUpdateInstallPrepared);
    connect(&m_unlockWatcher, &QFutureWatcher<UnlockSetupResult>::finished,
            this, [this]() {
                const UnlockSetupResult result = m_unlockWatcher.result();
                if (result.method == QStringLiteral("pin")) {
                    handlePinResult(result);
                } else {
                    handleHelloResult(result);
                }
            });
    qApp->installEventFilter(this);

    // Silent startup check; a prompt appears only when a newer build exists.
    QTimer::singleShot(6000, this, [this]() { m_update.check(false); });

    if (!dbOk) {
        QTimer::singleShot(0, this, [this]() { showError(T("error.db")); });
    }
}

MainWindow::~MainWindow()
{
    m_syncTimer.stop();
    m_masterKey.fill('\0');
}

void MainWindow::buildUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_menuBar = new QMenuBar(this);
    m_menuBar->setObjectName("mainMenuBar");
    buildMenuBar();
    m_menuBar->setVisible(false);

    m_stack = new QStackedWidget(this);
    root->addWidget(m_menuBar);
    root->addWidget(m_stack, 1);

    m_syncTimer.setInterval(m_syncIntervalMinutes * 60000);
    connect(&m_syncTimer, &QTimer::timeout, this, &MainWindow::onSyncNow);

    // One looping animation is reused by every vault page; the target is
    // attached when the toolbar is built.
    m_syncSpin = new QPropertyAnimation(this);
    m_syncSpin->setPropertyName("iconRotation");
    m_syncSpin->setDuration(1400);
    m_syncSpin->setStartValue(0.0);
    m_syncSpin->setEndValue(360.0);
    m_syncSpin->setLoopCount(-1);
    m_syncSpin->setEasingCurve(QEasingCurve::Linear);

    m_lockTimer.setSingleShot(true);
    m_lockTimer.setInterval(m_autoLockMinutes * 60000);
    connect(&m_lockTimer, &QTimer::timeout, this, &MainWindow::onLockVault);
    m_clipboardTimer.setSingleShot(true);
    connect(&m_clipboardTimer, &QTimer::timeout,
            this, &MainWindow::onClearClipboard);
    m_clipboardTickTimer.setInterval(200);
    connect(&m_clipboardTickTimer, &QTimer::timeout,
            this, &MainWindow::updateClipboardProgress);

    // Do not query Windows Hello synchronously here: WinRT can block the GUI
    // thread. The real support check runs in the worker when Hello is chosen.
    m_helloSupported = WinHello::available();

    struct Hotkey {
        QString sequence;
        void (MainWindow::*slot)();
    };
    const QList<Hotkey> hotkeys = {
        {QStringLiteral("Ctrl+N"), &MainWindow::onNewEntry},
        {QStringLiteral("Ctrl+E"), &MainWindow::onEditEntry},
        {QStringLiteral("F2"), &MainWindow::onEditEntry},
        {QStringLiteral("Delete"), &MainWindow::onDeleteEntry},
        {QStringLiteral("Ctrl+Shift+C"), &MainWindow::onCopySelectedPassword},
        {QStringLiteral("Ctrl+S"), &MainWindow::onSyncNow},
        {QStringLiteral("F5"), &MainWindow::onSyncNow},
        {QStringLiteral("Ctrl+L"), &MainWindow::onLockVault},
        {QStringLiteral("Ctrl+,"), &MainWindow::onOpenSettings},
        {QStringLiteral("Ctrl+Shift+G"), &MainWindow::onGeneratePassword},
        {QStringLiteral("Ctrl+Shift+R"), &MainWindow::onToggleReveal},
    };
    for (const Hotkey &hotkey : hotkeys) {
        auto *shortcut = new QShortcut(QKeySequence(hotkey.sequence), this);
        shortcut->setContext(Qt::ApplicationShortcut);
        connect(shortcut, &QShortcut::activated, this, hotkey.slot);
    }
    auto *quitShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Q")),
                                       this);
    quitShortcut->setContext(Qt::ApplicationShortcut);
    connect(quitShortcut, &QShortcut::activated, this, [this]() { close(); });

    auto *searchShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+F")),
                                         this);
    searchShortcut->setContext(Qt::ApplicationShortcut);
    connect(searchShortcut, &QShortcut::activated,
            this, &MainWindow::focusSearch);
    auto *groupsShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+G")),
                                         this);
    groupsShortcut->setContext(Qt::ApplicationShortcut);
    connect(groupsShortcut, &QShortcut::activated,
            this, &MainWindow::focusGroups);
    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    connect(escapeShortcut, &QShortcut::activated, this, [this]() {
        if (m_page != Page::Vault || modalDialogActive()) {
            return;
        }
        if (m_search && m_search->hasFocus() && !m_search->text().isEmpty()) {
            m_search->clear();
        } else if (m_groupTree && m_groupTree->hasFocus()
                   && m_groupTree->topLevelItem(0)) {
            m_groupTree->setCurrentItem(m_groupTree->topLevelItem(0));
        }
    });

    // If this device already has quick unlock configured, start from a locked
    // state and ask for Hello/PIN immediately instead of showing the welcome
    // screen with an extra button.
    if (currentUnlockMethod() != SignInMethod::None && !m_accountId.isEmpty()
        && m_store.hasAccount()) {
        onLockVault();
    } else {
        showWelcomePage();
    }
}

void MainWindow::fillLanguageCombo(QComboBox *combo)
{
    combo->clear();
    combo->addItem(QStringLiteral("English"), QStringLiteral("en"));
    combo->addItem(QStringLiteral("Українська"), QStringLiteral("ua"));
    combo->addItem(QStringLiteral("Русский"), QStringLiteral("ru"));
    combo->addItem(QStringLiteral("Ελληνικά"), QStringLiteral("el"));
    combo->addItem(QStringLiteral("Polski"), QStringLiteral("pl"));

    const int index = combo->findData(I18n::instance().language());
    combo->setCurrentIndex(index >= 0 ? index : 0);
    connect(combo, QOverload<int>::of(&QComboBox::activated),
            this, &MainWindow::onLanguageComboActivated);
}

void MainWindow::onLanguageComboActivated(int index)
{
    auto *combo = qobject_cast<QComboBox *>(sender());
    if (!combo) {
        return;
    }
    const QString code = combo->itemData(index).toString();
    if (code.isEmpty() || code == I18n::instance().language()) {
        return;
    }

    const QString directory = QDir(QCoreApplication::applicationDirPath())
                                  .filePath(QStringLiteral("resources/i18n"));
    QString error;
    if (!I18n::instance().load(code, directory, &error)) {
        showError(error);
        const int current = combo->findData(I18n::instance().language());
        if (current >= 0) {
            combo->setCurrentIndex(current);
        }
        return;
    }

    m_settings.setValue("language", code);
    m_settings.sync();
}

void MainWindow::onLanguageChanged()
{
    setWindowTitle(T("app.title"));
    buildMenuBar();
    rebuildCurrentPage();
}

void MainWindow::buildMenuBar()
{
    if (!m_menuBar) {
        return;
    }

    const QList<QAction *> oldActions = m_menuBar->actions();
    const QList<QMenu *> oldMenus = m_menuBar->findChildren<QMenu *>();
    m_menuBar->clear();
    qDeleteAll(oldActions);
    qDeleteAll(oldMenus);

    m_revealAction = nullptr;
    m_editAction = nullptr;
    m_deleteAction = nullptr;
    m_copyAction = nullptr;

    auto *file = m_menuBar->addMenu(T("menu.file"));

    auto *syncAction = new QAction(T("vault.syncNow"), m_menuBar);
    syncAction->setShortcuts({QKeySequence(QStringLiteral("Ctrl+S")),
                              QKeySequence(Qt::Key_F5)});
    connect(syncAction, &QAction::triggered, this, &MainWindow::onSyncNow);
    file->addAction(syncAction);

    auto *lockAction = new QAction(T("common.lock"), m_menuBar);
    lockAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+L")));
    connect(lockAction, &QAction::triggered, this, &MainWindow::onLockVault);
    file->addAction(lockAction);

    auto *settingsAction = new QAction(T("common.settings"), m_menuBar);
    settingsAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+,")));
    connect(settingsAction, &QAction::triggered, this, &MainWindow::onOpenSettings);
    file->addAction(settingsAction);

    auto *logoutAction = new QAction(T("common.logout"), m_menuBar);
    connect(logoutAction, &QAction::triggered, this, &MainWindow::onLogout);
    file->addAction(logoutAction);
    file->addSeparator();

    auto *exitAction = new QAction(T("menu.exit"), m_menuBar);
    exitAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    file->addAction(exitAction);

    auto *entries = m_menuBar->addMenu(T("menu.entries"));

    auto *addAction = new QAction(T("vault.addEntry"), m_menuBar);
    addAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    connect(addAction, &QAction::triggered, this, &MainWindow::onNewEntry);
    entries->addAction(addAction);

    m_editAction = new QAction(T("vault.editEntry"), m_menuBar);
    m_editAction->setShortcuts({QKeySequence(QStringLiteral("Ctrl+E")),
                                QKeySequence(Qt::Key_F2)});
    connect(m_editAction, &QAction::triggered, this, &MainWindow::onEditEntry);
    entries->addAction(m_editAction);

    m_copyAction = new QAction(T("common.copy"), m_menuBar);
    m_copyAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")));
    connect(m_copyAction, &QAction::triggered,
            this, &MainWindow::onCopySelectedPassword);
    entries->addAction(m_copyAction);

    auto *detailsAction = new QAction(T("context.details"), m_menuBar);
    connect(detailsAction, &QAction::triggered, this, &MainWindow::onOpenDetails);
    entries->addAction(detailsAction);

    m_deleteAction = new QAction(T("vault.deleteEntry"), m_menuBar);
    m_deleteAction->setShortcut(QKeySequence(Qt::Key_Delete));
    connect(m_deleteAction, &QAction::triggered, this, &MainWindow::onDeleteEntry);
    entries->addAction(m_deleteAction);
    entries->addSeparator();

    m_revealAction = new QAction(m_menuBar);
    m_revealAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+R")));
    connect(m_revealAction, &QAction::triggered,
            this, &MainWindow::onToggleReveal);
    entries->addAction(m_revealAction);

    auto *tools = m_menuBar->addMenu(T("menu.tools"));

    auto *generateAction = new QAction(T("gen.title"), m_menuBar);
    generateAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+G")));
    connect(generateAction, &QAction::triggered, this, &MainWindow::onGeneratePassword);
    tools->addAction(generateAction);

    auto *updateAction = new QAction(T("update.check"), m_menuBar);
    connect(updateAction, &QAction::triggered, this, &MainWindow::checkForUpdates);
    tools->addAction(updateAction);

    // Menu-owned actions only have WindowShortcut context by default; make
    // them application-wide so hotkeys work with any widget focused.
    std::function<void(QMenu *)> registerShortcuts = [this, &registerShortcuts](QMenu *menu) {
        for (QAction *action : menu->actions()) {
            if (action->menu()) {
                registerShortcuts(action->menu());
                continue;
            }
            // Show the hint in the menu, but let one QShortcut own the key
            // so an action is never triggered twice.
            const QString hint = action->shortcut().toString(
                QKeySequence::NativeText);
            if (!hint.isEmpty() && !action->text().contains(QLatin1Char('\t'))) {
                action->setText(action->text() + QStringLiteral("\t") + hint);
            }
            action->setShortcut(QKeySequence());
            QWidget::addAction(action);
        }
    };
    for (QAction *top : m_menuBar->actions()) {
        if (top->menu()) {
            registerShortcuts(top->menu());
        }
    }

    // The same actions are mirrored into the title-bar overflow menu so the
    // command set is available from both the classic menu bar and the M3 app bar.
    delete m_appMenu;
    m_appMenu = new QMenu(this);
    for (QAction *top : m_menuBar->actions()) {
        if (!top->menu()) {
            continue;
        }
        QMenu *group = m_appMenu->addMenu(top->icon(), top->text());
        for (QAction *action : top->menu()->actions()) {
            group->addAction(action);
        }
    }

    updateRevealButton();
    m_menuBar->setVisible(m_page == Page::Vault);
}

void MainWindow::showAppMenu(QPushButton *anchor)
{
    if (!m_appMenu || !anchor) {
        return;
    }
    const QPoint position = anchor->mapToGlobal(
        QPoint(0, anchor->height()));
    m_appMenu->exec(position);
}

void MainWindow::clearPage()
{
    if (!m_stack) {
        return;
    }
    stopPulse(m_syncDot, m_syncPulse);
    stopPulse(m_messageLabel, m_messagePulse);
    if (m_syncSpin) {
        m_syncSpin->stop();
        m_syncSpin->setTargetObject(nullptr);
    }
    m_syncButton = nullptr;
    while (m_stack->count() > 0) {
        QWidget *widget = m_stack->widget(0);
        m_stack->removeWidget(widget);
        widget->deleteLater();
    }
    if (m_menuBar) {
        m_menuBar->setVisible(false);
    }
    m_messageLabel = nullptr;
    m_search = nullptr;
    m_table = nullptr;
    m_vaultSplitter = nullptr;
    m_groupPane = nullptr;
    m_groupTitle = nullptr;
    m_collapsedGroups = nullptr;
    m_groupTree = nullptr;
    m_syncDot = nullptr;
    m_syncLabel = nullptr;
    m_lastSyncLabel = nullptr;
    m_emptyLabel = nullptr;
    m_countLabel = nullptr;
    m_statusBar = nullptr;
    m_clipboardLabel = nullptr;
    m_clipboardProgress = nullptr;
    m_pinEdit = nullptr;
    m_pinConfirmEdit = nullptr;
}

void MainWindow::addPage(QWidget *page)
{
    m_stack->addWidget(page);
    m_stack->setCurrentWidget(page);

    if (!m_animationsEnabled) {
        return;
    }

    auto *effect = new QGraphicsOpacityEffect(page);
    effect->setOpacity(0.0);
    page->setGraphicsEffect(effect);

    auto *animation = new QPropertyAnimation(effect, "opacity", page);
    animation->setDuration(220);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QPropertyAnimation::finished, page,
            [page]() { page->setGraphicsEffect(nullptr); });
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::startPulse(QWidget *widget, QPropertyAnimation *&animation,
                            qreal from, qreal to)
{
    stopPulse(widget, animation);
    if (!widget || !m_animationsEnabled) {
        return;
    }

    auto *effect = new QGraphicsOpacityEffect(widget);
    effect->setOpacity(from);
    widget->setGraphicsEffect(effect);

    animation = new QPropertyAnimation(effect, "opacity", widget);
    animation->setDuration(900);
    animation->setKeyValueAt(0.0, from);
    animation->setKeyValueAt(0.5, to);
    animation->setKeyValueAt(1.0, from);
    animation->setEasingCurve(QEasingCurve::InOutSine);
    animation->setLoopCount(-1);
    animation->start();
}

void MainWindow::stopPulse(QWidget *widget, QPropertyAnimation *&animation)
{
    if (animation) {
        animation->stop();
        animation->deleteLater();
        animation = nullptr;
    }
    if (widget) {
        // The widget owns its graphics effect; removing it deletes the effect.
        widget->setGraphicsEffect(nullptr);
    }
}

void MainWindow::animateStaggered(const QList<QWidget *> &widgets)
{
    if (!m_animationsEnabled || widgets.isEmpty()) {
        return;
    }

    auto *group = new QParallelAnimationGroup(widgets.first());
    for (int i = 0; i < widgets.size(); ++i) {
        QWidget *widget = widgets.at(i);
        auto *effect = new QGraphicsOpacityEffect(widget);
        effect->setOpacity(0.0);
        widget->setGraphicsEffect(effect);

        auto *animation = new QPropertyAnimation(effect, "opacity", widget);
        animation->setDuration(190);
        animation->setStartValue(0.0);
        animation->setEndValue(1.0);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        connect(animation, &QPropertyAnimation::finished, widget,
                [widget]() { widget->setGraphicsEffect(nullptr); });

        if (i == 0) {
            group->addAnimation(animation);
        } else {
            auto *sequence = new QSequentialAnimationGroup(group);
            sequence->addPause(qMin(i * 35, 210));
            sequence->addAnimation(animation);
            group->addAnimation(sequence);
        }
    }
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::rebuildCurrentPage()
{
    switch (m_page) {
    case Page::Welcome:
        showWelcomePage();
        break;
    case Page::Create:
        showCreatePage();
        break;
    case Page::Restore:
        showRestorePage();
        break;
    case Page::Verify:
        showVerifyPage();
        break;
    case Page::Cloud:
        showCloudPage();
        break;
    case Page::UnlockSetup:
        showUnlockSetupPage();
        break;
    case Page::PinSetup:
        showPinPage(UnlockPurpose::Setup);
        break;
    case Page::PinUnlock:
        showPinPage(UnlockPurpose::Unlock);
        break;
    case Page::Locked:
        showLockedPage();
        break;
    case Page::Settings:
        showSettingsPage();
        break;
    case Page::Vault:
        showVaultPage();
        break;
    }
}

void MainWindow::showWelcomePage()
{
    m_page = Page::Welcome;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(24, 18, 24, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(560);
    card->setMaximumWidth(640);

    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(12);
    auto *badge = newLabel(QString(), "appMark");
    badge->setPixmap(AppLogo::pixmap(28));
    form->addWidget(badge, 0, Qt::AlignLeft);
    form->addSpacing(14);
    form->addWidget(newLabel(T("app.title"), "display"));
    form->addWidget(newLabel(T("app.tagline"), "subtitle"));
    form->addSpacing(18);
    auto *seedHint = newLabel(T("welcome.subtitle"), "hint");
    seedHint->setWordWrap(true);
    form->addWidget(seedHint);
    form->addWidget(newLabel(m_store.hasAccount() ? T("welcome.hasAccount")
                                                  : T("welcome.noAccount"),
                             "hint"));
    form->addSpacing(18);

    auto *buttons = newButtonRow();
    const SignInMethod method = currentUnlockMethod();
    if (method != SignInMethod::None && !m_accountId.isEmpty()) {
        auto *unlockButton = newButton(T("unlock.quick"), "primary", card);
        connect(unlockButton, &QPushButton::clicked,
                this, &MainWindow::onQuickUnlock);
        buttons->addWidget(unlockButton, 1);
    }
    auto *createButton = newButton(T("welcome.create"),
                                   method == SignInMethod::None ? "primary"
                                                                : "tonal", card);
    connect(createButton, &QPushButton::clicked, this, &MainWindow::onStartCreate);
    auto *restoreButton = newButton(T("welcome.restore"), "outlined", card);
    connect(restoreButton, &QPushButton::clicked, this, &MainWindow::onStartRestore);
    buttons->addWidget(createButton, 1);
    buttons->addWidget(restoreButton, 1);
    form->addLayout(buttons);

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();

    addPage(page);
}

void MainWindow::onStartCreate()
{
    ++m_requestToken;
    m_flow = Flow::Create;
    m_cloudMode = CloudMode::Setup;
    m_cloudEnabled = false;
    m_cloudPassword.clear();
    m_cloudConfirm.clear();
    m_seedWords.clear();
    m_verifyPositions.clear();
    m_verifyInputs.clear();
    m_restoreText.clear();
    m_masterKey.clear();
    m_accountId.clear();
    showCreatePage();
}

void MainWindow::showCreatePage()
{
    if (m_seedWords.size() != 12) {
        m_pending = Bip39::generate(12);
        m_seedWords = Bip39::words(m_pending.mnemonic);
        m_masterKey = m_pending.masterKey;
        m_accountId = m_pending.accountId;
    }

    m_page = Page::Create;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 22, 28, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(760);
    card->setMaximumWidth(860);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(14);
    addHeading(form, T("seed.titleCreate"), T("seed.subtitleCreate"));

    QList<QWidget *> cells;
    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(10);
    for (int col = 0; col < 4; ++col) {
        grid->setColumnStretch(col, 1);
    }
    for (int i = 0; i < m_seedWords.size(); ++i) {
        auto *cell = new QFrame(card);
        cell->setObjectName("wordCell");
        auto *cellLayout = new QVBoxLayout(cell);
        cellLayout->setContentsMargins(12, 8, 12, 8);
        cellLayout->setSpacing(2);
        cellLayout->addWidget(newLabel(QString::number(i + 1), "wordIndex"));
        cellLayout->addWidget(newLabel(m_seedWords.at(i), "wordText"));
        grid->addWidget(cell, i / 4, i % 4);
        cells.append(cell);
    }
    form->addLayout(grid);
    form->addSpacing(8);

    auto *buttons = newButtonRow();
    auto *copyButton = newButton(T("seed.copy"), "tonal", card);
    connect(copyButton, &QPushButton::clicked, this, &MainWindow::onCopyPhrase);
    auto *nextButton = newButton(T("seed.confirmSaved"), "primary", card);
    connect(nextButton, &QPushButton::clicked, this, &MainWindow::onSeedSaved);
    auto *backButton = newButton(T("common.back"), "outlined", card);
    connect(backButton, &QPushButton::clicked, this, &MainWindow::showWelcomePage);
    buttons->addWidget(copyButton, 1);
    buttons->addWidget(backButton, 1);
    buttons->addWidget(nextButton, 1);
    form->addLayout(buttons);

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();

    addPage(page);
    animateStaggered(cells);
}

void MainWindow::onCopyPhrase()
{
    copySecret(m_pending.mnemonic);
    setPageMessage(T("seed.copied"));
}

void MainWindow::onSeedSaved()
{
    if (m_pending.mnemonic.isEmpty()) {
        showError(T("seed.notLoaded"));
        return;
    }
    showVerifyPage();
}

void MainWindow::onStartRestore()
{
    ++m_requestToken;
    m_flow = Flow::Restore;
    m_cloudMode = CloudMode::Setup;
    m_cloudEnabled = false;
    m_cloudPassword.clear();
    m_cloudConfirm.clear();
    m_restoreText.clear();
    m_seedWords.clear();
    m_verifyPositions.clear();
    m_verifyInputs.clear();
    m_masterKey.clear();
    m_accountId.clear();
    showRestorePage();
}

void MainWindow::showRestorePage()
{
    m_page = Page::Restore;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 22, 28, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(560);
    card->setMaximumWidth(640);

    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(14);
    addHeading(form, T("seed.titleRestore"), T("seed.subtitleRestore"));

    auto *edit = new QPlainTextEdit(card);
    edit->setPlaceholderText(T("seed.enterWords"));
    edit->setMinimumHeight(150);
    edit->setPlainText(m_restoreText);
    connect(edit, &QPlainTextEdit::textChanged, this,
            [this, edit]() { m_restoreText = edit->toPlainText(); });
    form->addWidget(edit);

    auto *buttons = newButtonRow();
    auto *nextButton = newButton(T("common.continue"), "primary", card);
    connect(nextButton, &QPushButton::clicked, this, &MainWindow::onRestoreSeed);
    auto *backButton = newButton(T("common.back"), "outlined", card);
    connect(backButton, &QPushButton::clicked, this, &MainWindow::showWelcomePage);
    buttons->addWidget(backButton, 1);
    buttons->addWidget(nextButton, 1);
    form->addLayout(buttons);

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();

    addPage(page);
}

void MainWindow::onRestoreSeed()
{
    const QString mnemonic = Bip39::normalize(m_restoreText);
    QString bip39Error;
    if (!Bip39::validate(mnemonic, &bip39Error)) {
        const QString message = bip39Error.isEmpty()
                                    ? T("seed.invalid")
                                    : T("seed.invalid") + QStringLiteral(" (")
                                          + bip39Error + QStringLiteral(")");
        setPageMessage(message, true);
        return;
    }

    const QByteArray seed = Bip39::seedFromMnemonic(mnemonic);
    m_masterKey = Bip39::masterKeyFromSeed(seed);
    m_accountId = Bip39::accountIdFromMasterKey(m_masterKey);
    m_seedWords = Bip39::words(mnemonic);
    m_pending.mnemonic = mnemonic;
    m_pending.seed = seed;
    m_pending.masterKey = m_masterKey;
    m_pending.accountId = m_accountId;

    restoreAccountLookup();
}

void MainWindow::prepareVerification()
{
    m_verifyPositions.clear();
    m_verifyInputs = QStringList(m_seedWords.size(), QString());
    while (m_verifyPositions.size() < 3 && !m_seedWords.isEmpty()) {
        const int position = QRandomGenerator::global()->bounded(m_seedWords.size());
        if (!m_verifyPositions.contains(position)) {
            m_verifyPositions.append(position);
        }
    }
}

void MainWindow::showVerifyPage()
{
    if (m_verifyPositions.size() != 3) {
        prepareVerification();
    }

    m_page = Page::Verify;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 22, 28, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(560);
    card->setMaximumWidth(560);

    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(14);
    addHeading(form, T("verify.title"), T("verify.subtitle"));

    for (int i = 0; i < m_verifyPositions.size(); ++i) {
        const int position = m_verifyPositions.at(i);
        auto *row = new QHBoxLayout;
        row->addWidget(newLabel(T("verify.word").arg(position + 1)));
        auto *edit = new QLineEdit(card);
        edit->setText(m_verifyInputs.value(position));
        edit->setPlaceholderText(T("seed.word"));
        connect(edit, &QLineEdit::textChanged, this,
                [this, position](const QString &text) {
                    if (m_verifyInputs.size() <= position) {
                        m_verifyInputs.resize(position + 1);
                    }
                    m_verifyInputs[position] = text;
                });
        row->addWidget(edit, 1);
        form->addLayout(row);
    }

    auto *buttons = newButtonRow();
    auto *checkButton = newButton(T("verify.check"), "primary", card);
    connect(checkButton, &QPushButton::clicked, this, &MainWindow::onVerify);
    auto *backButton = newButton(T("common.back"), "outlined", card);
    connect(backButton, &QPushButton::clicked, this, [this]() {
        if (m_flow == Flow::Create) {
            showCreatePage();
        } else {
            showRestorePage();
        }
    });
    buttons->addWidget(backButton, 1);
    buttons->addWidget(checkButton, 1);
    form->addLayout(buttons);

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();

    addPage(page);
}

void MainWindow::onVerify()
{
    if (m_verifyPositions.size() != 3) {
        return;
    }
    for (int position : m_verifyPositions) {
        const QString expected = m_seedWords.value(position);
        const QString actual = m_verifyInputs.value(position).trimmed();
        if (expected.isEmpty() || actual.compare(expected, Qt::CaseInsensitive) != 0) {
            setPageMessage(T("verify.mismatch"), true);
            return;
        }
    }

    setPageMessage(T("verify.success"));
    if (m_flow == Flow::Create) {
        // Persist the vault on this device immediately. Everything after this
        // point is optional, so a lost connection can never cost the vault.
        const AccountMeta meta = makeMeta(QString(), QByteArray(), QByteArray());
        QString dbError;
        if (!m_store.saveAccount(meta, &dbError)) {
            showError(T("error.db"));
            return;
        }
        m_meta = meta;
        rememberDeviceAccount();
        showUnlockSetupPage();
    } else {
        restoreAccountLookup();
    }
}

void MainWindow::showCloudPage()
{
    m_page = Page::Cloud;
    clearPage();

    const bool unlock = (m_cloudMode == CloudMode::Unlock);
    const bool change = (m_cloudMode == CloudMode::Change);

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(28, 18, 28, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(560);
    card->setMaximumWidth(640);

    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(14);
    addHeading(form, unlock ? T("cloud.required")
                            : (change ? T("settings.cloudTitle") : T("cloud.title")),
               T("cloud.subtitle"));

    if (!unlock) {
        auto *enable = new QCheckBox(T("cloud.enable"), card);
        enable->setChecked(m_cloudEnabled);
        connect(enable, &QCheckBox::toggled, this,
                [this](bool checked) { m_cloudEnabled = checked; });
        form->addWidget(enable);
    }

    auto *passwordRow = new QHBoxLayout;
    passwordRow->addWidget(newLabel(T("common.password")));
    auto *passwordEdit = new QLineEdit(card);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setText(m_cloudPassword);
    connect(passwordEdit, &QLineEdit::textChanged, this,
            [this](const QString &text) { m_cloudPassword = text; });
    passwordRow->addWidget(passwordEdit, 1);
    form->addLayout(passwordRow);

    if (!unlock) {
        auto *confirmRow = new QHBoxLayout;
        confirmRow->addWidget(newLabel(T("common.confirmPassword")));
        auto *confirmEdit = new QLineEdit(card);
        confirmEdit->setEchoMode(QLineEdit::Password);
        confirmEdit->setText(m_cloudConfirm);
        connect(confirmEdit, &QLineEdit::textChanged, this,
                [this](const QString &text) { m_cloudConfirm = text; });
        confirmRow->addWidget(confirmEdit, 1);
        form->addLayout(confirmRow);
    }

    form->addWidget(newLabel(T("cloud.hint"), "hint"));

    auto *buttons = newButtonRow();
    auto *continueButton = newButton(T("common.continue"), "primary", card);
    connect(continueButton, &QPushButton::clicked,
            this, &MainWindow::onCloudContinue);

    QPushButton *skipButton = nullptr;
    if (!unlock) {
        skipButton = newButton(change ? T("common.cancel") : T("common.skip"),
                               "outlined", card);
        connect(skipButton, &QPushButton::clicked, this, &MainWindow::onCloudSkip);
    }

    auto *backButton = newButton(T("common.back"), "outlined", card);
    connect(backButton, &QPushButton::clicked, this, [this]() {
        if (m_cloudMode == CloudMode::Unlock) {
            showWelcomePage();
        } else if (m_cloudMode == CloudMode::Change) {
            showSettingsPage();
        } else {
            showVerifyPage();
        }
    });
    buttons->addWidget(backButton);
    if (skipButton) {
        buttons->addWidget(skipButton);
    }
    buttons->addStretch();
    buttons->addWidget(continueButton);
    form->addLayout(buttons);

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();

    addPage(page);
}

void MainWindow::onCloudContinue()
{
    if (m_cloudMode == CloudMode::Unlock) {
        requestCloudUnlock();
        return;
    }
    if (m_cloudMode == CloudMode::Change) {
        applyCloudChange();
        return;
    }

    if (!m_cloudEnabled) {
        m_hasCloudPassword = false;
        m_cloudPassword.clear();
        m_cloudConfirm.clear();
        saveAccountAndUpload(makeMeta(QString(), QByteArray(), QByteArray()));
        return;
    }

    if (m_cloudPassword.size() < 10) {
        setPageMessage(T("cloud.weak"), true);
        return;
    }
    if (m_cloudPassword != m_cloudConfirm) {
        setPageMessage(T("cloud.mismatch"), true);
        return;
    }

    const QByteArray salt = Crypto::randomBytes(16);
    QByteArray dk = Crypto::scrypt(m_cloudPassword.toUtf8(), salt,
                                   1 << 15, 8, 1, 32);
    const QByteArray wrapped = Crypto::aesGcmEncrypt(dk, m_masterKey);
    const QString verifier = Crypto::toHex(Crypto::sha256(dk));
    dk.fill('\0');
    if (wrapped.isEmpty() || verifier.isEmpty()) {
        showError(T("error.wrap"));
        return;
    }

    m_hasCloudPassword = true;
    m_cloudPassword.clear();
    m_cloudConfirm.clear();
    saveAccountAndUpload(makeMeta(verifier, wrapped, salt));
}

void MainWindow::onCloudSkip()
{
    if (m_cloudMode == CloudMode::Unlock) {
        showWelcomePage();
        return;
    }
    if (m_cloudMode == CloudMode::Change) {
        showSettingsPage();
        return;
    }
    m_cloudEnabled = false;
    onCloudContinue();
}

void MainWindow::applyCloudChange()
{
    AccountMeta meta;
    if (!m_cloudEnabled) {
        meta = makeMeta(QString(), QByteArray(), QByteArray());
    } else {
        if (m_cloudPassword.size() < 10) {
            setPageMessage(T("cloud.weak"), true);
            return;
        }
        if (m_cloudPassword != m_cloudConfirm) {
            setPageMessage(T("cloud.mismatch"), true);
            return;
        }

        const QByteArray salt = Crypto::randomBytes(16);
        QByteArray dk = Crypto::scrypt(m_cloudPassword.toUtf8(), salt,
                                       1 << 15, 8, 1, 32);
        const QByteArray wrapped = Crypto::aesGcmEncrypt(dk, m_masterKey);
        const QString verifier = Crypto::toHex(Crypto::sha256(dk));
        dk.fill('\0');
        if (wrapped.isEmpty() || verifier.isEmpty()) {
            showError(T("error.wrap"));
            return;
        }
        meta = makeMeta(verifier, wrapped, salt);
    }

    QString dbError;
    if (!m_store.saveAccount(meta, &dbError)) {
        showError(T("error.db"));
        return;
    }
    m_meta = meta;
    rememberDeviceAccount();

    const int token = ++m_requestToken;
    m_api.putAccount(meta, [this, token, meta](bool ok, const QString &error) {
        if (!validResponse(token, Page::Cloud)) {
            return;
        }
        if (!ok) {
            showError(apiError(error));
            return;
        }
        m_hasCloudPassword = !meta.verifier.isEmpty();
        m_cloudPassword.clear();
        m_cloudConfirm.clear();
        showSettingsPage();
        setPageMessage(T("settings.saved"));
    });
}

AccountMeta MainWindow::makeMeta(const QString &verifier,
                                 const QByteArray &wrapped,
                                 const QByteArray &salt) const
{
    AccountMeta meta;
    meta.accountId = m_accountId;
    meta.wrappedKey = wrapped;
    meta.wrapSalt = salt;
    meta.verifier = verifier;
    meta.updatedAt = QDateTime::currentMSecsSinceEpoch();
    return meta;
}

void MainWindow::saveAccountAndUpload(const AccountMeta &meta)
{
    QString dbError;
    if (!m_store.saveAccount(meta, &dbError)) {
        showError(T("error.db"));
        return;
    }
    m_meta = meta;
    rememberDeviceAccount();

    const int token = ++m_requestToken;
    m_api.putAccount(meta, [this, token](bool ok, const QString &error) {
        if (!validResponse(token, Page::Cloud)) {
            return;
        }
        if (!ok) {
            showError(apiError(error));
            return;
        }
        openVault();
    });
}

void MainWindow::restoreAccountLookup()
{
    setPageMessage(T("common.syncing"));
    const int token = ++m_requestToken;
    m_api.getAccount(m_accountId, QString(),
                     [this, token](bool ok, const AccountMeta &meta,
                                   bool hasCloudPassword, const QString &error) {
        if (!validResponse(token, Page::Restore)) {
            return;
        }
        if (!ok) {
            showError(apiError(error));
            return;
        }

        m_meta = meta;
        rememberDeviceAccount();
        m_wrapSalt = meta.wrapSalt;
        if (!hasCloudPassword) {
            m_hasCloudPassword = false;
            QString dbError;
            if (!m_store.saveAccount(meta, &dbError)) {
                showError(T("error.db"));
                return;
            }
            showUnlockSetupPage();
            return;
        }

        m_hasCloudPassword = true;
        m_cloudMode = CloudMode::Unlock;
        m_cloudEnabled = true;
        m_cloudPassword.clear();
        m_cloudConfirm.clear();
        showCloudPage();
    });
}

void MainWindow::requestCloudUnlock()
{
    if (m_cloudPassword.isEmpty()) {
        setPageMessage(T("error.missingFields"), true);
        return;
    }

    const QByteArray password = m_cloudPassword.toUtf8();
    const QByteArray dk = Crypto::scrypt(password, m_wrapSalt, 1 << 15, 8, 1, 32);
    const QString verifier = Crypto::toHex(Crypto::sha256(dk));
    if (dk.size() != 32) {
        showError(T("error.wrap"));
        return;
    }

    const int token = ++m_requestToken;
    m_api.getAccount(m_accountId, verifier,
                     [this, token, dk](bool ok, const AccountMeta &meta,
                                       bool hasCloudPassword, const QString &error) {
        Q_UNUSED(hasCloudPassword);
        if (!validResponse(token, Page::Cloud)) {
            return;
        }
        if (!ok) {
            showError(apiError(error) == T("error.network") ? T("error.network")
                                                            : T("error.cloudWrong"));
            return;
        }

        const QByteArray wrapped = meta.wrappedKey;
        if (wrapped.size() <= 12) {
            showError(T("error.wrap"));
            return;
        }

        QByteArray storedKey;
        if (!Crypto::aesGcmDecrypt(dk, wrapped.left(12), wrapped.mid(12),
                                   &storedKey)) {
            showError(T("error.wrap"));
            return;
        }
        if (storedKey != m_masterKey) {
            storedKey.fill('\0');
            showError(T("error.cloudWrong"));
            return;
        }

        m_masterKey = storedKey;
        m_meta = meta;
        rememberDeviceAccount();
        QString dbError;
        if (!m_store.saveAccount(meta, &dbError)) {
            showError(T("error.db"));
            return;
        }
        showUnlockSetupPage();
    });
}

void MainWindow::finishInitialSetup()
{
    if (m_flow == Flow::Create) {
        // The account is already saved locally in onVerify(). Uploading is
        // best effort: an offline device still has a fully working vault and
        // the pending changes will be pushed by the next sync.
        const int token = ++m_requestToken;
        m_api.putAccount(m_meta, [this, token](bool ok, const QString &error) {
            if (token != m_requestToken) {
                return;
            }
            if (!ok) {
                setSyncState("error", apiError(error));
            }
            showVaultPage();
            onSyncNow();
        });
        return;
    }

    // Restored vaults already have their account metadata on the device.
    showVaultPage();
    onSyncNow();
}

void MainWindow::openVault()
{
    if (currentUnlockMethod() == SignInMethod::None
        && !unlockPromptSkipped() && !m_accountId.isEmpty()) {
        showUnlockSetupPage();
        return;
    }
    showVaultPage();
    onSyncNow();
}

void MainWindow::showVaultPage()
{
    m_page = Page::Vault;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QHBoxLayout(page);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    outer->addWidget(buildToolRail());

    auto *main = new QVBoxLayout;
    main->setContentsMargins(0, 0, 0, 0);
    main->setSpacing(0);
    main->addWidget(buildVaultToolbar());

    auto *splitter = new QSplitter(Qt::Horizontal, page);
    splitter->setObjectName("vaultSplitter");
    m_vaultSplitter = splitter;
    auto *groupPane = buildGroupPane();
    m_groupPane = groupPane;
    groupPane->setMinimumWidth(36);
    splitter->addWidget(groupPane);
    splitter->addWidget(buildEntryListPane());
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>() << 220 << 780);
    splitter->setCollapsible(0, true);
    splitter->setCollapsible(1, false);
    connect(splitter, &QSplitter::splitterMoved,
            this, &MainWindow::onVaultSplitterMoved);
    if (QSplitterHandle *handle = splitter->handle(1)) {
        handle->setCursor(compactResizeCursor());
    }
    main->addWidget(splitter, 1);
    main->addWidget(buildStatusBar());
    outer->addLayout(main, 1);

    addPage(page);
    buildMenuBar();

    reloadEntries();
    normalizeLegacyGroups();
    if (m_syncInFlight) {
        setSyncState("busy", T("common.syncing"));
    } else {
        // A vault that has already synchronized is not offline just because
        // the application was restarted and no request is in flight yet.
        const bool synced = m_store.lastSync() > 0;
        setSyncState(synced ? "ok" : "idle",
                     synced ? T("common.synced") : T("common.offline"));
    }
    updateLastSyncLabel();
    m_syncTimer.start();
    applyTimerSettings();
}

QFrame *MainWindow::buildVaultToolbar()
{
    auto *bar = new QFrame;
    bar->setObjectName("vaultToolbar");

    auto *layout = new QHBoxLayout(bar);
    layout->setContentsMargins(24, 12, 20, 12);
    layout->setSpacing(12);

    auto *toolbarLogo = newLabel(QString(), "appMark", bar);
    toolbarLogo->setPixmap(AppLogo::pixmap(22));
    layout->addWidget(toolbarLogo);

    auto *titles = new QVBoxLayout;
    titles->setSpacing(2);
    titles->addWidget(newLabel(T("vault.title"), "headline"));
    titles->addWidget(newLabel(T("vault.entries"), "subtitle"));
    layout->addLayout(titles);
    layout->addStretch();

    m_search = new QLineEdit(bar);
    m_search->setObjectName(QStringLiteral("searchField"));
    m_search->setPlaceholderText(T("vault.searchPlaceholder"));
    m_search->setClearButtonEnabled(true);
    m_search->setFixedWidth(340);
    m_search->setFixedHeight(44);
    auto *searchIcon = new QAction(uiIcon(UiIcons::Kind::Search, m_theme),
                                   QString(), m_search);
    m_search->addAction(searchIcon, QLineEdit::LeadingPosition);
    connect(m_search, &QLineEdit::textChanged, this, &MainWindow::onSearchChanged);
    layout->addWidget(m_search);
    return bar;
}

QFrame *MainWindow::buildToolRail()
{
    auto *rail = new QFrame;
    rail->setObjectName(QStringLiteral("toolRail"));
    rail->setFixedWidth(72);

    auto *layout = new QVBoxLayout(rail);
    layout->setContentsMargins(6, 12, 6, 12);
    layout->setSpacing(8);

    auto addTool = [this, layout, rail](UiIcons::Kind kind,
                                        const QString &objectName,
                                        int iconSize, const QString &tooltip,
                                        auto slot) -> QPushButton * {
        QPushButton *button = nullptr;
        if (kind == UiIcons::Kind::Sync) {
            auto *spinner = new RotatingIconButton(rail);
            spinner->setObjectName(objectName);
            spinner->setSpinnerIcon(uiIcon(kind, m_theme));
            spinner->setIconSize(QSize(iconSize, iconSize));
            spinner->setToolTip(tooltip);
            connect(spinner, &QPushButton::clicked, rail, slot);
            m_syncButton = spinner;
            if (m_syncSpin) {
                m_syncSpin->setTargetObject(spinner);
            }
            button = spinner;
        } else {
            button = newButton(QString(), objectName, rail);
            button->setIcon(uiIcon(kind, m_theme,
                                   objectName == QStringLiteral("fab")));
            button->setIconSize(QSize(iconSize, iconSize));
            button->setToolTip(tooltip);
            connect(button, &QPushButton::clicked, rail, slot);
        }
        layout->addWidget(button, 0, Qt::AlignHCenter);
        return button;
    };

    addTool(UiIcons::Kind::Add, QStringLiteral("fab"), 26,
            QStringLiteral("%1  (Ctrl+N)").arg(T("vault.addEntry")),
            [this]() { onNewEntry(); });
    layout->addSpacing(8);
    addTool(UiIcons::Kind::Sync, QStringLiteral("toolIcon"), 22,
            QStringLiteral("%1  (Ctrl+S)").arg(T("vault.syncNow")),
            [this]() { onSyncNow(); });
    addTool(UiIcons::Kind::Lock, QStringLiteral("toolIcon"), 22,
            QStringLiteral("%1  (Ctrl+L)").arg(T("common.lock")),
            [this]() { onLockVault(); });
    addTool(UiIcons::Kind::Settings, QStringLiteral("toolIcon"), 22,
            QStringLiteral("%1  (Ctrl+,)").arg(T("common.settings")),
            [this]() { onOpenSettings(); });

    layout->addStretch();
    addTool(UiIcons::Kind::Exit, QStringLiteral("toolIcon"), 22,
            T("common.logout"), [this]() { onLogout(); });
    return rail;
}

QFrame *MainWindow::buildGroupPane()
{
    auto *pane = new QFrame;
    pane->setObjectName("groupPane");

    auto *layout = new QVBoxLayout(pane);
    layout->setContentsMargins(10, 14, 6, 10);
    layout->setSpacing(6);

    m_groupTitle = newLabel(T("groups.title"), "sectionTitle", pane);
    layout->addWidget(m_groupTitle);

    m_groupTree = new GroupTreeWidget(pane);
    m_groupTree->setObjectName("groupTree");
    m_groupTree->setHeaderHidden(true);
    m_groupTree->setRootIsDecorated(false);
    m_groupTree->setIndentation(0);
    m_groupTree->setIconSize(QSize(18, 18));
    m_groupTree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_groupTree->setAlternatingRowColors(false);
    m_groupTree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_groupTree->setItemDelegate(new NoFocusRectDelegate(m_groupTree));
    m_groupTree->setToolTip(T("vault.dropToGroup"));
    m_groupTree->setDropHandler(
        [this](const QString &id, const QString &group) {
            moveEntryToGroup(id, group);
        });
    // React to selection changes, not only to the current item: programmatic
    // and accessibility-driven selection can change without moving current.
    connect(m_groupTree, &QTreeWidget::itemSelectionChanged, this,
            &MainWindow::onGroupSelectionChanged);
    layout->addWidget(m_groupTree, 1);

    // When the splitter squeezes this pane, show a narrow vertical label
    // instead of the tree. Clicking it restores the normal group list.
    m_collapsedGroups = new VerticalTextButton(T("groups.title"), pane);
    m_collapsedGroups->setVisible(false);
    connect(m_collapsedGroups, &QPushButton::clicked, this, [this]() {
        if (m_vaultSplitter) {
            const int total = m_vaultSplitter->width();
            m_vaultSplitter->setSizes(
                QList<int>() << 200 << qMax(240, total - 200));
        }
    });
    layout->addWidget(m_collapsedGroups, 1);

    pane->installEventFilter(this);
    rebuildGroupTree();
    updateGroupPaneMode();
    return pane;
}

QFrame *MainWindow::buildStatusBar()
{
    m_statusBar = new QFrame;
    m_statusBar->setObjectName("statusBar");

    auto *layout = new QHBoxLayout(m_statusBar);
    layout->setContentsMargins(20, 8, 20, 8);
    layout->setSpacing(10);

    m_syncDot = newLabel(QString(), "syncDot", m_statusBar);
    m_syncDot->setProperty("state", "idle");
    m_syncLabel = newLabel(T("common.offline"), "chip", m_statusBar);
    m_lastSyncLabel = newLabel(QString(), "chip", m_statusBar);
    m_countLabel = newLabel(QString(), "chip", m_statusBar);

    layout->addWidget(m_syncDot);
    layout->addWidget(m_syncLabel);
    layout->addWidget(m_lastSyncLabel);
    layout->addWidget(m_countLabel);
    layout->addStretch();

    m_clipboardLabel = newLabel(QString(), "chip", m_statusBar);
    m_clipboardLabel->setObjectName(QStringLiteral("chipHighlight"));
    m_clipboardProgress = new QProgressBar(m_statusBar);
    m_clipboardProgress->setObjectName("clipboardProgress");
    m_clipboardProgress->setTextVisible(false);
    m_clipboardProgress->setFixedHeight(6);
    m_clipboardProgress->setFixedWidth(160);
    layout->addWidget(m_clipboardLabel);
    layout->addWidget(m_clipboardProgress);

    updateClipboardProgress();
    return m_statusBar;
}

QFrame *MainWindow::buildEntryListPane()
{
    auto *listPane = new QFrame;
    listPane->setObjectName("entryList");

    auto *layout = new QVBoxLayout(listPane);
    layout->setContentsMargins(20, 16, 20, 20);
    layout->setSpacing(12);

    auto *header = new QHBoxLayout;
    header->setSpacing(10);
    auto *entriesMark = newLabel(QString(), nullptr, listPane);
    entriesMark->setPixmap(UiIcons::pixmap(UiIcons::Kind::Details,
                                           UiIcons::color(m_theme == QStringLiteral("dark"),
                                                          true), 20));
    entriesMark->setFixedSize(20, 20);
    header->addWidget(entriesMark);
    header->addWidget(newLabel(T("vault.entries"), "sectionTitle"));
    header->addStretch();
    layout->addLayout(header);

    m_table = new EntryTableWidget(0, 6, listPane);
    m_table->setHorizontalHeaderLabels(QStringList()
                                       << T("vault.service")
                                       << T("vault.login")
                                       << T("vault.password")
                                       << T("vault.group")
                                       << T("vault.note")
                                       << T("vault.updated"));
    m_table->verticalHeader()->setVisible(false);
    m_table->setShowGrid(true);
    m_table->setGridStyle(Qt::SolidLine);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(false);
    m_table->setItemDelegate(new NoFocusRectDelegate(m_table));
    m_table->setContextMenuPolicy(Qt::CustomContextMenu);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setCursor(compactResizeCursor());
    connect(m_table, &QTableWidget::doubleClicked,
            this, &MainWindow::onCellDoubleClicked);
    connect(m_table, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onTableContextMenu);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
        updateVaultActions();
        if (m_table && m_page == Page::Vault) {
            m_table->setFocus();
        }
    });
    connect(m_table, &QTableWidget::itemClicked, this,
            [this](QTableWidgetItem *item) {
                if (item && m_table) {
                    m_table->setCurrentCell(item->row(), item->column());
                    m_table->setFocus();
                }
            });
    // Ctrl+C copies the selected cell. The shortcut is application-wide because
    // the table viewport is not always the Qt focus widget after a mouse click.
    auto *copyCellShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+C")),
                                           this);
    copyCellShortcut->setContext(Qt::ApplicationShortcut);
    connect(copyCellShortcut, &QShortcut::activated, this, [this]() {
        if (m_page != Page::Vault || modalDialogActive() || !m_table) {
            return;
        }
        for (QWidget *focus = QApplication::focusWidget(); focus;
             focus = focus->parentWidget()) {
            if (qobject_cast<QLineEdit *>(focus)
                || qobject_cast<QTextEdit *>(focus)
                || qobject_cast<QPlainTextEdit *>(focus)
                || qobject_cast<QComboBox *>(focus)) {
                return;
            }
            if (focus == this) {
                break;
            }
        }
        copyCellValue(m_table->currentIndex());
    });
    layout->addWidget(m_table, 1);

    m_emptyLabel = newLabel(T("vault.empty"), "hint");
    m_emptyLabel->setAlignment(Qt::AlignHCenter);
    m_emptyLabel->setVisible(false);
    layout->addWidget(m_emptyLabel);

    m_messageLabel = addMessageLabel(layout);
    return listPane;
}

void MainWindow::updateRevealButton()
{
    const QString text = T(m_reveal ? "vault.hide" : "vault.reveal");
    if (m_revealAction) {
        m_revealAction->setText(text);
    }
}

void MainWindow::setPageMessage(const QString &text, bool isError)
{
    if (!m_messageLabel) {
        if (!text.isEmpty()) {
            showError(text);
        }
        return;
    }
    QString state = QStringLiteral("info");
    if (isError) {
        state = QStringLiteral("error");
    } else if (!text.isEmpty()) {
        const QStringList successes = {
            T("seed.copied"), T("verify.success"), T("settings.saved"),
            T("unlock.saved"), T("unlock.disabled"), T("vault.copied"),
            T("vault.groupsReset"), T("common.synced")
        };
        const QString movedPrefix =
            T("vault.movedToGroup").split(QLatin1Char('%')).first();
        if (successes.contains(text)
            || (!movedPrefix.isEmpty() && text.startsWith(movedPrefix))) {
            state = QStringLiteral("success");
        }
    }

    m_messageLabel->setProperty("state", state);
    m_messageLabel->setText(text);
    m_messageLabel->setVisible(!text.isEmpty());
    if (QStyle *style = m_messageLabel->style()) {
        style->polish(m_messageLabel);
    }
    if (text == T("common.working")) {
        startPulse(m_messageLabel, m_messagePulse, 0.45, 1.0);
    } else {
        stopPulse(m_messageLabel, m_messagePulse);
    }
}

void MainWindow::showError(const QString &message)
{
    QMessageBox::warning(this, T("common.error"), message);
}

QString MainWindow::apiError(const QString &error) const
{
    const QString lower = error.toLower();
    if (lower.contains(QStringLiteral("network"))
        || lower.contains(QStringLiteral("connect"))
        || lower.contains(QStringLiteral("timeout"))
        || lower.contains(QStringLiteral("timed out"))
        || lower.contains(QStringLiteral("host"))
        || lower.contains(QStringLiteral("offline"))
        || lower.contains(QStringLiteral("ssl"))
        || lower.contains(QStringLiteral("tls"))) {
        return T("error.network");
    }
    return T("error.server");
}

bool MainWindow::validResponse(int token, Page expectedPage) const
{
    return token == m_requestToken && m_page == expectedPage
           && !m_masterKey.isEmpty();
}

bool MainWindow::saveEntry(const VaultEntry &entry)
{
    QJsonObject object;
    object.insert("id", entry.id);
    object.insert("service", entry.service);
    object.insert("login", entry.login);
    object.insert("password", entry.password);
    object.insert("note", entry.note);
    object.insert("group", entry.group);
    object.insert("updatedAt", QJsonValue::fromVariant(QVariant(entry.updatedAt)));
    object.insert("deleted", entry.deleted);

    const QByteArray json = QJsonDocument(object).toJson(QJsonDocument::Compact);
    QByteArray nonce;
    const QByteArray blob = Crypto::aesGcmEncrypt(m_masterKey, json, &nonce);
    if (nonce.isEmpty() || blob.size() <= nonce.size()) {
        return false;
    }

    ServerRecord record;
    record.id = entry.id;
    record.ciphertext = blob.mid(nonce.size());
    record.nonce = nonce;
    record.updatedAt = entry.updatedAt;
    record.deleted = entry.deleted;

    QString dbError;
    if (!m_store.saveLocalRecord(record, &dbError)) {
        showError(T("error.db"));
        return false;
    }
    return true;
}

void MainWindow::reloadEntries()
{
    m_entries.clear();
    if (!m_masterKey.isEmpty()) {
        for (const ServerRecord &record : m_store.records()) {
            if (record.deleted) {
                continue;
            }

            QByteArray payload = record.ciphertext;
            if (record.nonce.size() == 12 && payload.startsWith(record.nonce)) {
                payload = payload.mid(record.nonce.size());
            }

            QByteArray plaintext;
            if (!Crypto::aesGcmDecrypt(m_masterKey, record.nonce, payload,
                                       &plaintext)) {
                continue;
            }

            QJsonParseError parseError;
            const QJsonDocument document =
                QJsonDocument::fromJson(plaintext, &parseError);
            if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
                continue;
            }

            const QJsonObject object = document.object();
            VaultEntry entry;
            entry.id = object.value("id").toString(record.id);
            entry.service = object.value("service").toString();
            entry.login = object.value("login").toString();
            entry.password = object.value("password").toString();
            entry.note = object.value("note").toString();
            entry.group = object.value("group").toString().trimmed();
            entry.updatedAt = object.value("updatedAt").toVariant().toLongLong();
            if (entry.updatedAt == 0) {
                entry.updatedAt = record.updatedAt;
            }
            entry.deleted = object.value("deleted").toBool(record.deleted);
            if (!entry.deleted) {
                m_entries.append(entry);
            }
        }
    }
    rebuildGroupTree();
    refreshTable();
}

void MainWindow::normalizeLegacyGroups()
{
    // Earlier builds assigned the currently selected tree row to every new
    // entry, so old records carry group values the user never chose. This
    // runs once per installation and clears those legacy assignments.
    bool changed = false;
    const QString v2Key = QStringLiteral("vault.groupsNormalizedV2");
    if (!m_settings.value(v2Key, false).toBool()) {
        bool allSaved = true;
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        for (const VaultEntry &stored : m_entries) {
            if (stored.group.isEmpty()) {
                continue;
            }
            VaultEntry entry = stored;
            entry.group.clear();
            entry.updatedAt = now;
            if (saveEntry(entry)) {
                changed = true;
            } else {
                allSaved = false;
            }
        }

        // Retry on the next launch if a local write failed.
        if (!allSaved) {
            return;
        }
        m_settings.setValue(v2Key, true);
        m_settings.sync();
        if (changed) {
            reloadEntries();
            setPageMessage(T("vault.groupsReset"));
        }
    }

    // The editable group field could also turn a stray keystroke (for example
    // "1") into a real group. Those numeric placeholders are not groups the
    // user chose; clear them once so custom-group filters stop showing entries
    // that belong to "All entries". Groups created through the explicit new
    // group button after this flag are kept.
    const QString v3Key = QStringLiteral("vault.groupsNormalizedV3");
    if (!m_settings.value(v3Key, false).toBool()) {
        bool allSaved = true;
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        for (const VaultEntry &stored : m_entries) {
            if (!isNumericPlaceholderGroup(stored.group)) {
                continue;
            }
            VaultEntry entry = stored;
            entry.group.clear();
            entry.updatedAt = now;
            if (saveEntry(entry)) {
                changed = true;
            } else {
                allSaved = false;
            }
        }

        if (!allSaved) {
            return;
        }
        m_settings.setValue(v3Key, true);
        m_settings.sync();
        if (changed) {
            reloadEntries();
            setPageMessage(T("vault.groupsReset"));
        }
    }

    if (changed) {
        syncAfterEdit();
    }
}

void MainWindow::refreshTable()
{
    if (!m_table) {
        return;
    }

    const QString filter = m_search ? m_search->text().trimmed() : QString();
    const QString group = selectedGroup();
    m_table->setRowCount(0);

    int row = 0;
    for (const VaultEntry &entry : m_entries) {
        if (!group.isEmpty() && entry.group != group) {
            continue;
        }
        if (!filter.isEmpty()
            && !entry.service.contains(filter, Qt::CaseInsensitive)
            && !entry.login.contains(filter, Qt::CaseInsensitive)
            && !entry.group.contains(filter, Qt::CaseInsensitive)
            && !entry.note.contains(filter, Qt::CaseInsensitive)) {
            continue;
        }

        m_table->insertRow(row);

        auto *serviceItem = new QTableWidgetItem(entry.service);
        serviceItem->setData(Qt::UserRole, entry.id);
        m_table->setItem(row, 0, serviceItem);
        m_table->setItem(row, 1, new QTableWidgetItem(entry.login));

        const QString password = entry.password.isEmpty()
                                     ? QStringLiteral("—")
                                     : (m_reveal ? entry.password
                                                 : QString(entry.password.size(),
                                                           QChar(0x2022)));
        auto *passwordItem = new QTableWidgetItem(password);
        passwordItem->setData(Qt::UserRole, entry.password);
        m_table->setItem(row, 2, passwordItem);
        m_table->setItem(row, 3, new QTableWidgetItem(entry.group));
        m_table->setItem(row, 4, new QTableWidgetItem(entry.note));
        m_table->setItem(row, 5, new QTableWidgetItem(
            entry.updatedAt > 0
                ? QDateTime::fromMSecsSinceEpoch(entry.updatedAt)
                      .toString(QStringLiteral("dd MMM yyyy HH:mm"))
                : QString()));
        ++row;
    }

    if (m_emptyLabel) {
        m_emptyLabel->setVisible(m_table->rowCount() == 0);
    }
    if (m_countLabel) {
        m_countLabel->setText(
            T("vault.entriesCount").arg(QString::number(m_table->rowCount())));
    }
    updateVaultActions();
}

void MainWindow::moveEntryToGroup(const QString &id, const QString &group)
{
    if (m_page != Page::Vault || id.isEmpty()) {
        return;
    }

    for (const VaultEntry &stored : m_entries) {
        if (stored.id != id) {
            continue;
        }
        VaultEntry entry = stored;
        if (entry.group == group) {
            return;
        }
        entry.group = group;
        entry.updatedAt = QDateTime::currentMSecsSinceEpoch();
        if (!saveEntry(entry)) {
            return;
        }
        // Follow the entry so it does not disappear behind the previous
        // group filter. Dropping on "All entries" clears the filter.
        if (!selectedGroup().isEmpty() && selectedGroup() != group) {
            m_selectedGroup = group;
        }
        reloadEntries();
        const QString name = group.isEmpty() ? T("groups.all") : group;
        setPageMessage(T("vault.movedToGroup").arg(name));
        syncAfterEdit();
        return;
    }
}

void MainWindow::rebuildGroupTree()
{
    if (!m_groupTree) {
        return;
    }

    const QString previous = m_selectedGroup;
    m_groupTree->blockSignals(true);
    m_groupTree->clear();

    // Groups are flat, tab-like rows: "All entries" followed by one row per
    // group. Keeping them as children of "All entries" made the selection look
    // nested and broke keyboard navigation between group tabs.
    auto *all = new QTreeWidgetItem(m_groupTree);
    all->setText(0, T("groups.all"));
    all->setData(0, Qt::UserRole, QString());
    all->setIcon(0, uiIcon(UiIcons::Kind::Folder, m_theme, true));

    QMap<QString, bool> groups;
    for (const VaultEntry &entry : m_entries) {
        if (!entry.group.isEmpty()) {
            groups.insert(entry.group, true);
        }
    }

    QMap<QString, QTreeWidgetItem *> items;
    for (const QString &group : groups.keys()) {
        auto *item = new QTreeWidgetItem(m_groupTree);
        item->setText(0, group);
        item->setData(0, Qt::UserRole, group);
        item->setIcon(0, uiIcon(UiIcons::Kind::Folder, m_theme));
        items.insert(group, item);
    }

    QTreeWidgetItem *target = all;
    if (!previous.isEmpty() && items.contains(previous)) {
        target = items.value(previous);
    } else {
        m_selectedGroup.clear();
    }

    m_groupTree->setCurrentItem(target);
    m_groupTree->blockSignals(false);
    m_selectedGroup = target->data(0, Qt::UserRole).toString();
}

QString MainWindow::selectedGroup() const
{
    return m_selectedGroup;
}

void MainWindow::onGroupSelectionChanged()
{
    auto *tree = qobject_cast<QTreeWidget *>(sender());
    if (!tree) {
        tree = m_groupTree;
    }
    QTreeWidgetItem *item = tree ? tree->currentItem() : nullptr;
    if (tree && tree->selectedItems().size() == 1) {
        item = tree->selectedItems().first();
    }
    m_selectedGroup = item ? item->data(0, Qt::UserRole).toString()
                           : QString();
    refreshTable();
}

void MainWindow::updateGroupPaneMode()
{
    if (!m_groupPane || !m_groupTree || !m_collapsedGroups) {
        return;
    }
    const bool collapsed = m_groupPane->width() <= 80;
    m_groupTree->setVisible(!collapsed);
    if (m_groupTitle) {
        m_groupTitle->setVisible(!collapsed);
    }
    m_collapsedGroups->setVisible(collapsed);
}

void MainWindow::onVaultSplitterMoved(int pos, int index)
{
    Q_UNUSED(pos);
    Q_UNUSED(index);
    updateGroupPaneMode();
}

void MainWindow::showEntryDetails(const VaultEntry &entry)
{
    QDialog dialog(this);
    dialog.setWindowTitle(T("vault.details"));
    auto *form = dialogForm(&dialog, T("vault.details"), 520);

    const QString password = entry.password.isEmpty()
                                 ? QStringLiteral("—")
                                 : (m_reveal ? entry.password
                                             : QString(entry.password.size(),
                                                       QChar(0x2022)));
    const QString updated = entry.updatedAt > 0
                                ? QDateTime::fromMSecsSinceEpoch(entry.updatedAt)
                                      .toString(QStringLiteral("dd MMM yyyy HH:mm"))
                                : QStringLiteral("—");

    auto *details = new QFrame(&dialog);
    details->setObjectName(QStringLiteral("detailCard"));
    auto *detailForm = new QFormLayout(details);
    detailForm->setContentsMargins(22, 18, 22, 18);
    detailForm->setSpacing(12);
    detailForm->addRow(newLabel(T("vault.service"), "detailLabel", details),
                 newLabel(entry.service, "detailValue", details));
    detailForm->addRow(newLabel(T("vault.login"), "detailLabel", details),
                 newLabel(entry.login.isEmpty() ? QStringLiteral("—") : entry.login,
                          "detailValue", details));
    detailForm->addRow(newLabel(T("vault.group"), "detailLabel", details),
                 newLabel(entry.group.isEmpty() ? QStringLiteral("—") : entry.group,
                          "detailValue", details));
    detailForm->addRow(newLabel(T("vault.password"), "detailLabel", details),
                 newLabel(password, "detailValue", details));
    detailForm->addRow(newLabel(T("vault.note"), "detailLabel", details),
                 newLabel(entry.note.isEmpty() ? QStringLiteral("—") : entry.note,
                          "detailValue", details));
    detailForm->addRow(newLabel(T("vault.updated"), "detailLabel", details),
                 newLabel(updated, "detailValue", details));
    form->addWidget(details);
    form->addSpacing(12);

    auto *buttons = newButtonRow();
    buttons->addStretch();
    auto *copyButton = newButton(T("common.copy"), "tonal", &dialog);
    connect(copyButton, &QPushButton::clicked, &dialog, [this, &entry]() {
        copySecret(entry.password);
        setPageMessage(T("vault.copied"));
    });
    auto *closeButton = newButton(T("common.close"), "primary", &dialog);
    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    buttons->addWidget(copyButton);
    buttons->addWidget(closeButton);
    form->addLayout(buttons);

    dialog.exec();
}

void MainWindow::updateVaultActions()
{
    const bool hasEntry = selectedEntry() != nullptr;
    for (QAction *action : {m_editAction, m_deleteAction,
                            m_copyAction, m_revealAction}) {
        if (action) {
            action->setEnabled(hasEntry);
        }
    }
}

const VaultEntry *MainWindow::selectedEntry() const
{
    if (!m_table) {
        return nullptr;
    }
    const int row = m_table->currentRow();
    if (row < 0 || !m_table->item(row, 0)) {
        return nullptr;
    }
    const QString id = m_table->item(row, 0)->data(Qt::UserRole).toString();
    for (const VaultEntry &entry : m_entries) {
        if (entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

bool MainWindow::execEntryDialog(VaultEntry *entry)
{
    const QString title = entry->id.isEmpty() ? T("vault.addEntry")
                                              : T("vault.editEntry");
    QDialog dialog(this);
    dialog.setWindowTitle(title);
    auto *content = dialogForm(&dialog, title, 480);

    auto *fields = new QFrame(&dialog);
    fields->setObjectName(QStringLiteral("dialogCard"));
    auto *form = new QFormLayout(fields);
    form->setContentsMargins(22, 18, 22, 18);
    form->setSpacing(12);

    // New entries always start in "All entries"; the tree selection is a
    // filter, not a default group for the record being created.
    if (entry->id.isEmpty()) {
        entry->group.clear();
    }

    auto *serviceEdit = new QLineEdit(entry->service, &dialog);
    auto *loginEdit = new QLineEdit(entry->login, &dialog);
    // The group field is a fixed list: "All entries" plus groups that already
    // exist in the vault. A separate button creates a new group explicitly,
    // so an accidental keystroke can no longer become a group like "1".
    auto *groupEdit = new QComboBox(&dialog);
    groupEdit->setEditable(false);
    groupEdit->addItem(T("groups.all"), QString());
    QMap<QString, bool> knownGroups;
    for (const VaultEntry &known : m_entries) {
        if (!known.group.isEmpty() && known.id != entry->id) {
            knownGroups.insert(known.group, true);
        }
    }
    for (const QString &group : knownGroups.keys()) {
        groupEdit->addItem(group, group);
    }
    if (!entry->group.isEmpty()) {
        int index = groupEdit->findData(entry->group);
        if (index < 0) {
            groupEdit->addItem(entry->group, entry->group);
            index = groupEdit->findData(entry->group);
        }
        groupEdit->setCurrentIndex(index);
    }

    auto *groupRow = new QHBoxLayout;
    groupRow->setSpacing(8);
    groupRow->addWidget(groupEdit, 1);
    auto *newGroupButton = newButton(T("groups.new"), "outlined", &dialog);
    connect(newGroupButton, &QPushButton::clicked, &dialog,
            [&dialog, groupEdit]() {
                bool ok = false;
                const QString name = QInputDialog::getText(
                                         &dialog, T("groups.newTitle"),
                                         T("groups.newTitle"),
                                         QLineEdit::Normal, QString(), &ok)
                                         .trimmed();
                if (!ok || name.isEmpty() || name == T("groups.all")) {
                    return;
                }
                if (groupEdit->findData(name) >= 0) {
                    QMessageBox::information(&dialog, T("groups.newTitle"),
                                             T("groups.duplicate"));
                    return;
                }
                groupEdit->addItem(name, name);
                groupEdit->setCurrentIndex(groupEdit->findData(name));
            });
    groupRow->addWidget(newGroupButton);
    auto *passwordEdit = new QLineEdit(entry->password, &dialog);
    auto *noteEdit = new QPlainTextEdit(entry->note, &dialog);
    noteEdit->setMinimumHeight(80);

    auto *passwordRow = new QHBoxLayout;
    passwordRow->addWidget(passwordEdit, 1);
    auto *generateButton = newButton(T("common.generate"), "outlined", &dialog);
    connect(generateButton, &QPushButton::clicked, &dialog,
            [passwordEdit]() { passwordEdit->setText(makeRandomPassword()); });
    passwordRow->addWidget(generateButton);

    form->addRow(T("vault.service"), serviceEdit);
    form->addRow(T("vault.login"), loginEdit);
    form->addRow(T("vault.group"), groupRow);
    form->addRow(T("vault.password"), passwordRow);
    form->addRow(T("vault.note"), noteEdit);
    content->addWidget(fields);
    content->addSpacing(12);

    auto *buttons = newButtonRow();
    buttons->addStretch();
    auto *saveButton = newButton(T("common.save"), "primary", &dialog);
    connect(saveButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    auto *cancelButton = newButton(T("common.cancel"), "outlined", &dialog);
    connect(cancelButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    buttons->addWidget(saveButton);
    buttons->addWidget(cancelButton);
    content->addLayout(buttons);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }
    if (serviceEdit->text().trimmed().isEmpty() || passwordEdit->text().isEmpty()) {
        showError(T("error.missingFields"));
        return false;
    }

    entry->service = serviceEdit->text().trimmed();
    entry->login = loginEdit->text().trimmed();
    // Use the item data, not its translated label, so "All entries" always
    // maps to an empty group in every language.
    entry->group = groupEdit->currentData().toString();
    entry->password = passwordEdit->text();
    entry->note = noteEdit->toPlainText().trimmed();
    return true;
}

QString MainWindow::makeRandomPassword(int length, bool symbols, bool numbers)
{
    QString alphabet = QStringLiteral("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ");
    if (numbers) {
        alphabet += QStringLiteral("0123456789");
    }
    if (symbols) {
        alphabet += QStringLiteral("!@#$%^&*()-_=+");
    }

    length = qMax(1, length);
    const QByteArray bytes = Crypto::randomBytes(length);
    if (bytes.size() != length) {
        return QString();
    }

    QString result;
    result.reserve(length);
    for (int i = 0; i < length; ++i) {
        const int index = static_cast<unsigned char>(bytes.at(i))
                          % static_cast<unsigned char>(alphabet.size());
        result.append(alphabet.at(index));
    }
    return result;
}

void MainWindow::onNewEntry()
{
    if (m_page != Page::Vault || modalDialogActive()) {
        return;
    }
    VaultEntry entry;
    // A new entry belongs to "All entries" until the user explicitly picks or
    // creates a group in the dialog. Inheriting the currently selected tree
    // row made records land in a group the user never chose. Keep the id empty
    // until the dialog is accepted so execEntryDialog() can recognise a new
    // record and clear the group regardless of the caller.
    entry.group.clear();
    entry.updatedAt = QDateTime::currentMSecsSinceEpoch();
    if (execEntryDialog(&entry)) {
        entry.id = Crypto::uuid();
    }
    if (!entry.id.isEmpty() && saveEntry(entry)) {
        if (entry.group.isEmpty()) {
            // Keep the new record visible instead of hiding it behind a group
            // filter the user did not intend to apply to it.
            m_selectedGroup.clear();
        }
        reloadEntries();
        syncAfterEdit();
    }
}

void MainWindow::onEditEntry()
{
    if (m_page != Page::Vault || modalDialogActive()) {
        return;
    }
    const VaultEntry *current = selectedEntry();
    if (!current) {
        setPageMessage(T("error.missingFields"), true);
        return;
    }
    VaultEntry entry = *current;
    if (execEntryDialog(&entry)) {
        entry.updatedAt = QDateTime::currentMSecsSinceEpoch();
        if (saveEntry(entry)) {
            reloadEntries();
            syncAfterEdit();
        }
    }
}

void MainWindow::onDeleteEntry()
{
    if (m_page != Page::Vault || modalDialogActive()) {
        return;
    }
    const VaultEntry *current = selectedEntry();
    if (!current) {
        setPageMessage(T("error.missingFields"), true);
        return;
    }

    QDialog dialog(this);
    auto *content = dialogForm(&dialog, T("vault.deleteEntry"), 420);
    auto *question = newLabel(T("vault.confirmDelete"));
    question->setWordWrap(true);
    content->addWidget(question);
    content->addSpacing(12);

    auto *buttons = newButtonRow();
    buttons->addStretch();
    auto *yesButton = newButton(T("common.yes"), "danger", &dialog);
    connect(yesButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    auto *noButton = newButton(T("common.no"), "outlined", &dialog);
    connect(noButton, &QPushButton::clicked, &dialog, &QDialog::reject);
    buttons->addWidget(yesButton);
    buttons->addWidget(noButton);
    content->addLayout(buttons);

    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    VaultEntry entry = *current;
    entry.deleted = true;
    entry.updatedAt = QDateTime::currentMSecsSinceEpoch();
    if (saveEntry(entry)) {
        reloadEntries();
        syncAfterEdit();
    }
}

void MainWindow::onGeneratePassword()
{
    if (m_page != Page::Vault || modalDialogActive()) {
        return;
    }
    QDialog dialog(this);
    dialog.setWindowTitle(T("gen.title"));
    auto *content = dialogForm(&dialog, T("gen.title"), 460);

    auto *fields = new QFrame(&dialog);
    fields->setObjectName(QStringLiteral("dialogCard"));
    auto *form = new QFormLayout(fields);
    form->setContentsMargins(22, 18, 22, 18);
    form->setSpacing(12);

    auto *lengthSpin = new QSpinBox(&dialog);
    lengthSpin->setRange(8, 64);
    lengthSpin->setValue(20);
    auto *symbolsCheck = new QCheckBox(T("gen.includeSymbols"), &dialog);
    symbolsCheck->setChecked(true);
    auto *numbersCheck = new QCheckBox(T("gen.includeNumbers"), &dialog);
    numbersCheck->setChecked(true);

    auto *resultEdit = new QLineEdit(&dialog);
    resultEdit->setReadOnly(true);
    resultEdit->setObjectName("mono");

    form->addRow(T("gen.length"), lengthSpin);
    form->addRow(symbolsCheck);
    form->addRow(numbersCheck);
    form->addRow(resultEdit);
    content->addWidget(fields);
    content->addSpacing(12);

    auto *buttons = newButtonRow();
    buttons->addStretch();
    auto *generateButton = newButton(T("common.generate"), "primary", &dialog);
    connect(generateButton, &QPushButton::clicked, &dialog, [=]() {
        resultEdit->setText(makeRandomPassword(lengthSpin->value(),
                                               symbolsCheck->isChecked(),
                                               numbersCheck->isChecked()));
    });
    auto *copyButton = newButton(T("common.copy"), "outlined", &dialog);
    connect(copyButton, &QPushButton::clicked, &dialog, [this, resultEdit]() {
        copySecret(resultEdit->text());
        setPageMessage(T("vault.copied"));
    });
    auto *closeButton = newButton(T("common.close"), "outlined", &dialog);
    connect(closeButton, &QPushButton::clicked, &dialog, &QDialog::accept);
    buttons->addWidget(generateButton);
    buttons->addWidget(copyButton);
    buttons->addWidget(closeButton);
    content->addLayout(buttons);

    generateButton->click();
    dialog.exec();
}

void MainWindow::onToggleReveal()
{
    if (m_page != Page::Vault) {
        return;
    }
    m_reveal = !m_reveal;
    updateRevealButton();
    refreshTable();
}

void MainWindow::onCopySelectedPassword()
{
    if (m_page != Page::Vault || modalDialogActive()) {
        return;
    }
    const VaultEntry *entry = selectedEntry();
    if (!entry) {
        setPageMessage(T("error.missingFields"), true);
        return;
    }
    copySecret(entry->password);
    setPageMessage(T("vault.copied"));
}

void MainWindow::onOpenDetails()
{
    if (m_page != Page::Vault || modalDialogActive()) {
        return;
    }
    const VaultEntry *entry = selectedEntry();
    if (entry) {
        showEntryDetails(*entry);
    }
}

void MainWindow::onCellDoubleClicked(const QModelIndex &index)
{
    if (!index.isValid() || m_page != Page::Vault
        || modalDialogActive()) {
        return;
    }
    if (m_table) {
        m_table->selectRow(index.row());
    }
    // Double-click opens the full editor; copying a cell is available through
    // Ctrl+C, the context menu, the Copy password action and Ctrl+Shift+C.
    onEditEntry();
}

void MainWindow::copyCellValue(const QModelIndex &index)
{
    if (!m_table || !index.isValid()) {
        return;
    }

    QString value = m_table->model()->data(index, Qt::DisplayRole).toString();
    if (index.column() == 2) {
        // The password cell shows bullets; copying must use the real secret.
        // Resolve the row directly instead of relying on the current index.
        const QTableWidgetItem *idItem = m_table->item(index.row(), 0);
        const QString id = idItem ? idItem->data(Qt::UserRole).toString()
                                  : QString();
        const VaultEntry *entry = nullptr;
        for (const VaultEntry &candidate : m_entries) {
            if (candidate.id == id) {
                entry = &candidate;
                break;
            }
        }
        if (!entry) {
            return;
        }
        value = entry->password;
    }
    if (value.isEmpty()) {
        return;
    }
    copySecret(value);
    setPageMessage(T("vault.copied"));
}

void MainWindow::onTableContextMenu(const QPoint &position)
{
    if (!m_table || m_page != Page::Vault) {
        return;
    }
    const QPoint global = QCursor::pos();
    const QPoint local = m_table->viewport()->mapFromGlobal(global);
    QTableWidgetItem *cell = m_table->itemAt(local);
    if (!cell) {
        cell = m_table->itemAt(position);
    }
    if (!cell) {
        return;
    }
    m_table->selectRow(cell->row());
    m_table->setCurrentCell(cell->row(), cell->column());

    const bool hasEntry = selectedEntry() != nullptr;
    QMenu menu(m_table);
    const QString theme = m_theme;
    auto addAction = [&menu, &theme](UiIcons::Kind kind, const QString &text,
                                     bool enabled, auto slot) {
        QAction *action = menu.addAction(uiIcon(kind, theme), text);
        action->setEnabled(enabled);
        QObject::connect(action, &QAction::triggered, &menu, slot);
        return action;
    };

    addAction(UiIcons::Kind::Details, T("context.details"), hasEntry,
              [this]() { onOpenDetails(); });
    addAction(UiIcons::Kind::Edit, T("vault.editEntry"), hasEntry,
              [this]() { onEditEntry(); });
    addAction(UiIcons::Kind::Copy, T("context.copyValue"), hasEntry,
              [this, index = QPersistentModelIndex(m_table->model()->index(
                         cell->row(), cell->column()))]() {
                  copyCellValue(QModelIndex(index));
              });
    addAction(UiIcons::Kind::Key, T("common.copy"), hasEntry,
              [this]() { onCopySelectedPassword(); });
    menu.addSeparator();
    addAction(UiIcons::Kind::Delete, T("vault.deleteEntry"), hasEntry,
              [this]() { onDeleteEntry(); });
    addAction(m_reveal ? UiIcons::Kind::EyeOff : UiIcons::Kind::Eye,
              T(m_reveal ? "vault.hide" : "vault.reveal"), hasEntry,
              [this]() { onToggleReveal(); });
    menu.addSeparator();
    addAction(UiIcons::Kind::Sync, T("vault.syncNow"), true,
              [this]() { onSyncNow(); });

    menu.exec(global);
}

void MainWindow::focusSearch()
{
    if (m_page != Page::Vault || !m_search) {
        return;
    }
    m_search->setFocus();
    m_search->selectAll();
}

void MainWindow::focusGroups()
{
    if (m_page != Page::Vault || !m_groupTree) {
        return;
    }
    m_groupTree->setFocus();
    if (m_groupTree->topLevelItem(0)) {
        m_groupTree->setCurrentItem(m_groupTree->topLevelItem(0));
    }
}

void MainWindow::onSearchChanged(const QString &text)
{
    Q_UNUSED(text);
    refreshTable();
}

void MainWindow::onSyncNow()
{
    if (m_page != Page::Vault || m_accountId.isEmpty()) {
        return;
    }
    if (m_syncInFlight) {
        // An edit happened while a request was in flight: run another full
        // push+pull as soon as the current one finishes, so no local change
        // is left waiting for the interval timer.
        m_syncPending = true;
        setSyncState("busy", T("common.syncing"));
        return;
    }

    m_syncPending = false;
    m_syncInFlight = true;
    setSyncState("busy", T("common.syncing"));

    const int token = ++m_requestToken;
    const QList<ServerRecord> dirty = m_store.dirtyRecords();
    if (dirty.isEmpty()) {
        fetchRemote(token);
        return;
    }

    m_api.postRecords(m_accountId, dirty,
                      [this, token, dirty](bool ok, const QString &error) {
        if (!validResponse(token, Page::Vault)) {
            return;
        }
        if (!ok) {
            finishSync(false, error);
            return;
        }
        QString dbError;
        for (const ServerRecord &record : dirty) {
            if (!m_store.markSynced(record.id, &dbError)) {
                finishSync(false, T("error.db"));
                return;
            }
        }
        fetchRemote(token);
    });
}

void MainWindow::fetchRemote(int token)
{
    m_api.getRecords(m_accountId, m_store.lastSync(),
                     [this, token](bool ok, const QList<ServerRecord> &records,
                                   qint64 serverTime, const QString &error) {
        if (!validResponse(token, Page::Vault)) {
            return;
        }
        if (!ok) {
            finishSync(false, error);
            return;
        }

        QString dbError;
        for (const ServerRecord &record : records) {
            // applyRemoteRecord returns false for an older/unchanged row; that
            // is a normal merge outcome, not a database failure.
            const bool applied = m_store.applyRemoteRecord(record, &dbError);
            if (!applied && !dbError.isEmpty()) {
                finishSync(false, T("error.db"));
                return;
            }
        }
        if (!m_store.setLastSync(serverTime, &dbError)) {
            finishSync(false, T("error.db"));
            return;
        }
        finishSync(true);
    });
}

void MainWindow::finishSync(bool ok, const QString &error)
{
    m_syncInFlight = false;
    if (ok) {
        setSyncState("ok", T("common.synced"));
    } else {
        setSyncState("error", T("common.offline"));
        showError(error == T("error.db") ? error : apiError(error));
    }
    updateLastSyncLabel();
    reloadEntries();

    if (m_syncPending && m_page == Page::Vault) {
        QTimer::singleShot(0, this, &MainWindow::onSyncNow);
    }
}

void MainWindow::syncAfterEdit()
{
    // Local save is already done by saveEntry(). Push it to the server and
    // pull any remote changes immediately, merging by updatedAt.
    onSyncNow();
}

void MainWindow::setSyncState(const QString &state, const QString &text)
{
    if (m_syncDot) {
        m_syncDot->setProperty("state", state);
        if (QStyle *style = m_syncDot->style()) {
            style->polish(m_syncDot);
        }
    }
    if (m_syncLabel) {
        m_syncLabel->setText(text);
    }
    if (state == QStringLiteral("busy")) {
        startPulse(m_syncDot, m_syncPulse, 0.35, 1.0);
        if (m_syncSpin && m_animationsEnabled
            && m_syncSpin->state() != QAbstractAnimation::Running) {
            m_syncSpin->start();
        }
    } else {
        stopPulse(m_syncDot, m_syncPulse);
        if (m_syncSpin) {
            m_syncSpin->stop();
        }
        if (m_syncButton) {
            m_syncButton->setIconRotation(0.0);
        }
    }
}

void MainWindow::updateLastSyncLabel()
{
    if (!m_lastSyncLabel) {
        return;
    }
    const qint64 last = m_store.lastSync();
    const QString value = last > 0
                              ? QDateTime::fromMSecsSinceEpoch(last)
                                    .toString(QStringLiteral("dd MMM yyyy HH:mm"))
                              : T("vault.never");
    m_lastSyncLabel->setText(T("vault.lastSync") + QStringLiteral(": ") + value);
}

void MainWindow::onLockVault()
{
    ++m_requestToken;
    m_syncTimer.stop();
    m_lockTimer.stop();
    m_clipboardTimer.stop();
    onClearClipboard();
    m_syncInFlight = false;
    m_syncPending = false;
    m_masterKey.fill('\0');
    m_wrapSalt.clear();
    // Keep the account id: quick sign-in must still be available after lock.
    if (m_accountId.isEmpty()) {
        AccountMeta saved;
        if (m_store.loadAccount(&saved)) {
            m_accountId = saved.accountId;
        }
    }
    m_meta = AccountMeta();
    m_entries.clear();
    m_selectedGroup.clear();
    m_pending = Bip39::Generated();
    m_seedWords.clear();
    m_verifyPositions.clear();
    m_verifyInputs.clear();
    m_restoreText.clear();
    m_cloudPassword.clear();
    m_cloudConfirm.clear();
    m_cloudEnabled = false;
    m_cloudMode = CloudMode::Setup;
    m_flow = Flow::None;
    m_setupFromSettings = false;
    m_unlockPurpose = UnlockPurpose::Unlock;

    const SignInMethod method = currentUnlockMethod();
    const UnlockSetupResult data = loadUnlockData();
    if (data.ok && method == SignInMethod::Pin) {
        showPinPage(UnlockPurpose::Unlock);
        setPageMessage(T("vault.locked"));
    } else if (data.ok && method == SignInMethod::Hello) {
        showLockedPage();
    } else {
        showWelcomePage();
        setPageMessage(T("vault.locked"));
    }
}

void MainWindow::showLockedPage()
{
    m_page = Page::Locked;
    m_unlockPurpose = UnlockPurpose::Unlock;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(24, 18, 24, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(560);
    card->setMaximumWidth(560);
    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(14);
    addHeading(form, T("vault.locked"), T("locked.hello"));

    auto *retryButton = newButton(T("unlock.quick"), "primary", card);
    connect(retryButton, &QPushButton::clicked, this, &MainWindow::onQuickUnlock);
    form->addWidget(retryButton);

    auto *seedButton = newButton(T("welcome.restore"), "outlined", card);
    connect(seedButton, &QPushButton::clicked, this, [this]() {
        ++m_requestToken;
        showWelcomePage();
    });
    form->addWidget(seedButton);

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();
    addPage(page);
    setPageMessage(T("common.working"));

    // Let the fade finish before a possible Windows Hello prompt appears.
    QTimer::singleShot(180, this, [this]() {
        if (m_page == Page::Locked && currentUnlockMethod() == SignInMethod::Hello) {
            beginHello(false);
        }
    });
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_groupPane && event->type() == QEvent::Resize) {
        updateGroupPaneMode();
    }
    if (m_page == Page::Vault && m_autoLockMinutes > 0) {
        switch (event->type()) {
        case QEvent::MouseMove:
        case QEvent::MouseButtonPress:
        case QEvent::KeyPress:
        case QEvent::Wheel:
            m_lockTimer.start();
            break;
        default:
            break;
        }
    }
    const bool tableKey = m_table
                          && (watched == m_table
                              || watched == m_table->viewport());
    if (m_page == Page::Vault && tableKey
        && event->type() == QEvent::KeyPress) {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Return
            || keyEvent->key() == Qt::Key_Enter) {
            onOpenDetails();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void MainWindow::loadSettings()
{
    m_theme = m_settings.value(QStringLiteral("ui.theme")).toString();
    if (m_theme != QStringLiteral("dark")) {
        m_theme = QStringLiteral("light");
    }
    m_animationsEnabled = m_settings.value(QStringLiteral("ui.animations"), true).toBool();
    m_syncIntervalMinutes = qBound(1,
                                   m_settings.value(QStringLiteral("sync.intervalMinutes"), 1).toInt(),
                                   120);
    m_autoLockMinutes = qBound(0,
                               m_settings.value(QStringLiteral("privacy.autoLockMinutes"), 5).toInt(),
                               120);
    m_clipboardTimeoutSeconds = qBound(0,
                                       m_settings.value(QStringLiteral("privacy.clipboardSeconds"), 30).toInt(),
                                       300);
}

void MainWindow::applyTheme()
{
    setStyleSheet(appStyleSheet(m_theme));
}

void MainWindow::applyTimerSettings()
{
    m_syncTimer.setInterval(m_syncIntervalMinutes * 60000);
    m_lockTimer.setInterval(m_autoLockMinutes * 60000);
    if (m_page == Page::Vault) {
        m_syncTimer.start();
        if (m_autoLockMinutes > 0) {
            m_lockTimer.start();
        } else {
            m_lockTimer.stop();
        }
    } else {
        m_lockTimer.stop();
    }
}

void MainWindow::copySecret(const QString &text)
{
    if (text.isEmpty()) {
        return;
    }
    QApplication::clipboard()->setText(text);
    m_clipboardValue = text;
    if (m_clipboardTimeoutSeconds > 0) {
        m_clipboardTimer.start(m_clipboardTimeoutSeconds * 1000);
        m_clipboardTickTimer.start();
    } else {
        m_clipboardTimer.stop();
        m_clipboardTickTimer.stop();
    }
    updateClipboardProgress();
}

void MainWindow::updateClipboardProgress()
{
    if (!m_statusBar || !m_clipboardLabel || !m_clipboardProgress) {
        return;
    }
    const int remaining = m_clipboardTimer.isActive()
                              ? m_clipboardTimer.remainingTime()
                              : 0;
    if (remaining <= 0) {
        m_clipboardLabel->clear();
        m_clipboardLabel->setVisible(false);
        m_clipboardProgress->setVisible(false);
        m_clipboardProgress->setValue(0);
        m_clipboardTickTimer.stop();
        return;
    }

    m_clipboardLabel->setVisible(true);
    m_clipboardProgress->setVisible(true);
    m_clipboardProgress->setRange(0, m_clipboardTimeoutSeconds * 1000);
    m_clipboardProgress->setValue(remaining);
    m_clipboardLabel->setText(
        T("vault.clipboardCountdown").arg((remaining + 999) / 1000));
}

void MainWindow::onClearClipboard()
{
    m_clipboardTimer.stop();
    m_clipboardTickTimer.stop();
    if (!m_clipboardValue.isEmpty()
        && QApplication::clipboard()->text() == m_clipboardValue) {
        QApplication::clipboard()->clear();
    }
    m_clipboardValue.clear();
    updateClipboardProgress();
}

void MainWindow::checkForUpdates()
{
    m_update.check(true);
}

void MainWindow::onUpdateCheckFinished(bool available, const UpdateInfo &info,
                                       const QString &error, bool manual)
{
    if (!error.isEmpty()) {
        if (manual) {
            showError(error);
        }
        return;
    }
    if (!available) {
        if (manual) {
            QMessageBox::information(this, T("update.title"),
                                     T("update.upToDate"));
        }
        return;
    }

    QString text = T("update.message")
                       .arg(info.version, AppVersion::current());
    if (!info.notes.isEmpty()) {
        QStringList bullets;
        for (const QString &note : info.notes) {
            bullets << (QString(QChar(0x2022)) + QLatin1Char(' ') + note);
        }
        text += QStringLiteral("\n\n") + T("update.notes") + QStringLiteral(":\n")
                + bullets.join(QLatin1Char('\n'));
    }

    QMessageBox dialog(QMessageBox::Information, T("update.title"), text,
                       QMessageBox::NoButton, this);
    QPushButton *download = dialog.addButton(T("update.download"),
                                             QMessageBox::AcceptRole);
    dialog.addButton(T("update.later"), QMessageBox::RejectRole);
    dialog.exec();
    if (dialog.clickedButton() == download) {
        m_update.downloadAndInstall();
    }
}

void MainWindow::onUpdateProgress(qint64 received, qint64 total)
{
    if (!m_updateProgress) {
        m_updateProgress = new QProgressDialog(this);
        m_updateProgress->setWindowTitle(T("update.title"));
        m_updateProgress->setLabelText(T("update.downloading"));
        m_updateProgress->setCancelButton(nullptr);
        m_updateProgress->setWindowModality(Qt::WindowModal);
        m_updateProgress->setAutoClose(false);
        m_updateProgress->setMinimum(0);
    }
    if (total > 0) {
        m_updateProgress->setMaximum(100);
        m_updateProgress->setValue(
            static_cast<int>(received * 100 / total));
    } else {
        m_updateProgress->setMaximum(0);
        m_updateProgress->setValue(static_cast<int>(received / 1024));
    }
    m_updateProgress->show();
}

void MainWindow::onUpdateInstallPrepared(const QString &error)
{
    if (m_updateProgress) {
        m_updateProgress->close();
        m_updateProgress->deleteLater();
        m_updateProgress = nullptr;
    }
    if (!error.isEmpty()) {
        showError(T("update.failed").arg(error));
        return;
    }
    QMessageBox::information(this, T("update.title"),
                             T("update.installing"));
    QTimer::singleShot(500, qApp,
                       []() { QCoreApplication::quit(); });
}

QString MainWindow::unlockKeyPrefix()
{
    QString id = m_accountId;
    if (id.isEmpty()) {
        AccountMeta meta;
        if (m_store.loadAccount(&meta)) {
            id = meta.accountId;
        }
    }
    return QStringLiteral("PassVault-") + id.left(16);
}

MainWindow::SignInMethod MainWindow::currentUnlockMethod() const
{
    if (m_accountId.isEmpty()) {
        return SignInMethod::None;
    }
    const QString method = m_settings.value(
        QStringLiteral("unlock/%1/method").arg(m_accountId)).toString();
    if (method == QStringLiteral("hello")) {
        return SignInMethod::Hello;
    }
    if (method == QStringLiteral("pin")) {
        return SignInMethod::Pin;
    }
    return SignInMethod::None;
}

UnlockSetupResult MainWindow::loadUnlockData() const
{
    UnlockSetupResult result;
    const QString prefix = QStringLiteral("unlock/%1/").arg(m_accountId);
    result.method = m_settings.value(prefix + QStringLiteral("method")).toString();
    result.challenge = QByteArray::fromHex(
        m_settings.value(prefix + QStringLiteral("challenge")).toByteArray());
    result.salt = QByteArray::fromHex(
        m_settings.value(prefix + QStringLiteral("salt")).toByteArray());
    result.nonce = QByteArray::fromHex(
        m_settings.value(prefix + QStringLiteral("nonce")).toByteArray());
    result.cipher = QByteArray::fromHex(
        m_settings.value(prefix + QStringLiteral("cipher")).toByteArray());
    result.ok = !result.method.isEmpty() && !result.salt.isEmpty()
                && !result.nonce.isEmpty() && !result.cipher.isEmpty();
    return result;
}

bool MainWindow::unlockPromptSkipped() const
{
    if (m_accountId.isEmpty()) {
        return false;
    }
    return m_settings.value(
        QStringLiteral("unlock/%1/skipped").arg(m_accountId), false).toBool();
}

void MainWindow::setUnlockPromptSkipped(bool skipped)
{
    if (m_accountId.isEmpty()) {
        return;
    }
    m_settings.setValue(QStringLiteral("unlock/%1/skipped").arg(m_accountId), skipped);
    m_settings.sync();
}

void MainWindow::saveUnlockData(const UnlockSetupResult &result)
{
    if (m_accountId.isEmpty()) {
        return;
    }
    const QString prefix = QStringLiteral("unlock/%1/").arg(m_accountId);
    m_settings.setValue(prefix + QStringLiteral("method"), result.method);
    m_settings.setValue(prefix + QStringLiteral("challenge"), result.challenge.toHex());
    m_settings.setValue(prefix + QStringLiteral("salt"), result.salt.toHex());
    m_settings.setValue(prefix + QStringLiteral("nonce"), result.nonce.toHex());
    m_settings.setValue(prefix + QStringLiteral("cipher"), result.cipher.toHex());
    m_settings.setValue(prefix + QStringLiteral("skipped"), false);
    m_settings.sync();
}

void MainWindow::clearUnlockData()
{
    if (m_accountId.isEmpty()) {
        return;
    }
    m_settings.remove(QStringLiteral("unlock/%1").arg(m_accountId));
    m_settings.sync();
}

void MainWindow::beginHello(bool setup)
{
    UnlockSetupResult data;
    if (setup) {
        if (m_accountId.isEmpty()) {
            showError(T("error.db"));
            return;
        }
        data.method = QStringLiteral("hello");
        data.challenge = Crypto::randomBytes(32);
        data.salt = Crypto::randomBytes(16);
        data.nonce = Crypto::randomBytes(12);
    } else {
        data = loadUnlockData();
        if (!data.ok || data.method != QStringLiteral("hello")) {
            showError(T("unlock.notConfigured"));
            return;
        }
    }

    const QString keyName = unlockKeyPrefix();
    const QByteArray master = setup ? m_masterKey : QByteArray();
    const int token = ++m_requestToken;
    data.token = token;
    m_unlockWatcher.setFuture(QtConcurrent::run(
        [data, keyName, master, setup]() mutable -> UnlockSetupResult {
            QString error;
            if (!WinHello::isSupported(&error)) {
                data.error = QStringLiteral("Windows Hello is not available on this device");
                return data;
            }
            if (setup && !WinHello::createCredential(keyName, &error)) {
                data.error = error.isEmpty() ? QStringLiteral("Windows Hello setup failed") : error;
                return data;
            }
            QByteArray signature;
            if (!WinHello::sign(keyName, data.challenge, &signature, &error)) {
                data.error = error.isEmpty() ? QStringLiteral("Windows Hello signing failed") : error;
                signature.fill('\0');
                return data;
            }
            QByteArray key = Crypto::sha256(signature + data.salt);
            signature.fill('\0');
            if (key.size() != 32) {
                data.error = QStringLiteral("Cannot derive Windows Hello key");
                return data;
            }
            data.derivedKey = key;
            if (setup) {
                data.cipher = Crypto::aesGcmEncrypt(key, master, &data.nonce);
                key.fill('\0');
                if (data.cipher.isEmpty()) {
                    data.error = QStringLiteral("Cannot protect the vault key");
                    return data;
                }
            }
            data.ok = true;
            return data;
        }));
    setPageMessage(T("common.working"));
}

void MainWindow::beginPin(bool setup)
{
    UnlockSetupResult data;
    if (setup) {
        if (m_accountId.isEmpty()) {
            showError(T("error.db"));
            return;
        }
        data.method = QStringLiteral("pin");
        data.challenge = Crypto::randomBytes(32);
        data.salt = Crypto::randomBytes(16);
        data.nonce = Crypto::randomBytes(12);
    } else {
        data = loadUnlockData();
        if (!data.ok || data.method != QStringLiteral("pin")) {
            showError(T("unlock.notConfigured"));
            return;
        }
    }

    const QString pin = m_pinEdit ? m_pinEdit->text() : QString();
    const QByteArray master = setup ? m_masterKey : QByteArray();
    const int token = ++m_requestToken;
    data.token = token;
    m_unlockWatcher.setFuture(QtConcurrent::run(
        [data, pin, master, setup]() mutable -> UnlockSetupResult {
            QByteArray key = Crypto::scrypt(pin.toUtf8(), data.salt,
                                            1 << 14, 8, 1, 32);
            if (key.size() != 32) {
                data.error = QStringLiteral("Cannot derive PIN key");
                return data;
            }
            data.derivedKey = key;
            if (setup) {
                data.cipher = Crypto::aesGcmEncrypt(key, master, &data.nonce);
                key.fill('\0');
                if (data.cipher.isEmpty()) {
                    data.error = QStringLiteral("Cannot protect the vault key");
                    return data;
                }
            }
            data.ok = true;
            return data;
        }));
    setPageMessage(T("common.working"));
}

void MainWindow::handleHelloResult(const UnlockSetupResult &result)
{
    if (result.token != m_requestToken) {
        return;
    }
    if (!result.ok) {
        setPageMessage(QString());
        // Closing the Windows Hello prompt is a normal user choice. Keep the
        // saved account and unlock data intact and simply let them try again.
        if (result.error.contains(QStringLiteral("cancelled"),
                                  Qt::CaseInsensitive)) {
            return;
        }
        if (result.error == QStringLiteral("Windows Hello is not available on this device")) {
            showError(T("unlock.helloUnavailable"));
        } else {
            showError(result.error.isEmpty() ? T("unlock.failed") : result.error);
        }
        return;
    }
    unlockWithDerivedKey(result.derivedKey,
                         m_unlockPurpose == UnlockPurpose::Setup, result);
}

void MainWindow::handlePinResult(const UnlockSetupResult &result)
{
    if (result.token != m_requestToken) {
        return;
    }
    if (!result.ok) {
        showError(result.error.isEmpty() ? T("unlock.failed") : result.error);
        return;
    }
    unlockWithDerivedKey(result.derivedKey,
                         m_unlockPurpose == UnlockPurpose::Setup, result);
}

void MainWindow::unlockWithDerivedKey(const QByteArray &key, bool setup,
                                      const UnlockSetupResult &result)
{
    QByteArray derived = key;
    if (setup) {
        saveUnlockData(result);
        derived.fill('\0');
        if (m_setupFromSettings) {
            m_setupFromSettings = false;
            showSettingsPage();
            setPageMessage(T("settings.saved"));
        } else {
            setPageMessage(T("unlock.saved"));
            QTimer::singleShot(650, this, &MainWindow::finishInitialSetup);
        }
        return;
    }

    QByteArray master;
    // aesGcmEncrypt stores nonce(12) || ciphertext || tag; the separate nonce
    // field is used for the AEAD IV, so skip the embedded prefix here.
    if (!Crypto::aesGcmDecrypt(derived, result.nonce,
                               result.cipher.mid(12), &master)) {
        derived.fill('\0');
        showError(T("unlock.failed"));
        return;
    }
    derived.fill('\0');
    if (Bip39::accountIdFromMasterKey(master) != m_accountId) {
        master.fill('\0');
        showError(T("unlock.failed"));
        return;
    }
    m_masterKey = master;
    if (!loadLocalAccountForUnlock()) {
        showError(T("error.db"));
        return;
    }
    m_unlockPurpose = UnlockPurpose::Setup;
    showVaultPage();
    onSyncNow();
}

bool MainWindow::loadLocalAccountForUnlock()
{
    AccountMeta meta;
    QString error;
    if (!m_store.loadAccount(&meta, &error)) {
        return false;
    }
    m_meta = meta;
    if (m_accountId.isEmpty()) {
        m_accountId = meta.accountId;
    }
    rememberDeviceAccount();
    return m_accountId == meta.accountId;
}

void MainWindow::rememberDeviceAccount()
{
    if (m_accountId.isEmpty()) {
        return;
    }
    m_settings.setValue(QStringLiteral("device.accountId"), m_accountId);
    m_settings.sync();
}

void MainWindow::showUnlockSetupPage()
{
    m_page = Page::UnlockSetup;
    m_unlockPurpose = UnlockPurpose::Setup;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(24, 18, 24, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(560);
    card->setMaximumWidth(600);
    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(14);
    addHeading(form, T("unlock.title"), T("unlock.subtitle"));

    auto *helloButton = newButton(T("unlock.windowsHello"), "primary", card);
    helloButton->setEnabled(m_helloSupported);
    connect(helloButton, &QPushButton::clicked, this, &MainWindow::onUnlockHello);
    auto *pinButton = newButton(T("unlock.pin"), "tonal", card);
    connect(pinButton, &QPushButton::clicked, this, &MainWindow::onUnlockPinChoice);
    auto *skipButton = newButton(T("common.skip"), "outlined", card);
    connect(skipButton, &QPushButton::clicked, this, &MainWindow::onUnlockSkip);
    form->addWidget(helloButton);
    form->addWidget(pinButton);
    form->addWidget(skipButton);

    if (!m_helloSupported) {
        form->addWidget(newLabel(T("unlock.helloUnavailable"), "hint"));
    }

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();
    addPage(page);
}

void MainWindow::showPinPage(UnlockPurpose purpose)
{
    m_page = purpose == UnlockPurpose::Setup ? Page::PinSetup : Page::PinUnlock;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(24, 18, 24, 24);
    outer->addStretch();

    auto *card = new QFrame(page);
    card->setObjectName("card");
    card->setMinimumWidth(560);
    card->setMaximumWidth(560);
    auto *form = new QVBoxLayout(card);
    form->setContentsMargins(40, 36, 40, 40);
    form->setSpacing(14);
    addHeading(form, purpose == UnlockPurpose::Setup ? T("unlock.pinSetupTitle")
                                                     : T("unlock.pinUnlockTitle"),
               T("unlock.pinSubtitle"));

    auto *pinRow = new QHBoxLayout;
    pinRow->addWidget(newLabel(T("unlock.pinCode")));
    m_pinEdit = new QLineEdit(card);
    m_pinEdit->setEchoMode(QLineEdit::Password);
    m_pinEdit->setMaxLength(32);
    connect(m_pinEdit, &QLineEdit::returnPressed,
            this, &MainWindow::onPinSubmit);
    pinRow->addWidget(m_pinEdit, 1);
    form->addLayout(pinRow);

    if (purpose == UnlockPurpose::Setup) {
        auto *confirmRow = new QHBoxLayout;
        confirmRow->addWidget(newLabel(T("unlock.confirmPin")));
        m_pinConfirmEdit = new QLineEdit(card);
        m_pinConfirmEdit->setEchoMode(QLineEdit::Password);
        m_pinConfirmEdit->setMaxLength(32);
        connect(m_pinConfirmEdit, &QLineEdit::returnPressed,
                this, &MainWindow::onPinSubmit);
        confirmRow->addWidget(m_pinConfirmEdit, 1);
        form->addLayout(confirmRow);
    }

    auto *buttons = newButtonRow();
    auto *submitButton = newButton(T("common.continue"), "primary", card);
    connect(submitButton, &QPushButton::clicked, this, &MainWindow::onPinSubmit);
    auto *backButton = newButton(T("common.back"), "outlined", card);
    connect(backButton, &QPushButton::clicked, this, &MainWindow::onPinBack);
    buttons->addWidget(backButton);
    buttons->addStretch();
    buttons->addWidget(submitButton);
    form->addLayout(buttons);

    m_messageLabel = addMessageLabel(form);
    outer->addWidget(card, 0, Qt::AlignHCenter);
    outer->addStretch();
    addPage(page);

    // The PIN field must be ready for typing as soon as the prompt appears.
    m_pinEdit->setFocus();
    QTimer::singleShot(0, m_pinEdit,
                       static_cast<void (QWidget::*)()>(&QWidget::setFocus));
}

void MainWindow::showSettingsPage()
{
    m_page = Page::Settings;
    clearPage();

    auto *page = new QWidget;
    auto *outer = new QVBoxLayout(page);
    outer->setContentsMargins(24, 18, 24, 24);
    outer->setSpacing(12);

    auto *top = new QHBoxLayout;
    auto *topLogo = newLabel(QString(), "appMark", page);
    topLogo->setPixmap(AppLogo::pixmap(22));
    top->addWidget(topLogo);
    auto *backIcon = newButton(QString(), "toolIcon", page);
    backIcon->setIcon(uiIcon(UiIcons::Kind::Back, m_theme));
    backIcon->setIconSize(QSize(20, 20));
    backIcon->setToolTip(T("common.back"));
    connect(backIcon, &QPushButton::clicked, this, &MainWindow::onSettingsBack);
    top->addWidget(backIcon);
    auto *heading = new QVBoxLayout;
    heading->addWidget(newLabel(T("settings.title"), "headline"));
    heading->addWidget(newLabel(T("settings.subtitle"), "subtitle"));
    top->addLayout(heading);
    top->addStretch();
    outer->addLayout(top);

    auto *main = new QHBoxLayout;
    main->setSpacing(14);

    auto *nav = new QListWidget(page);
    nav->setObjectName("settingsNav");
    nav->setFixedWidth(210);
    nav->setIconSize(QSize(20, 20));
    nav->setSelectionMode(QAbstractItemView::SingleSelection);
    // The default item delegate draws a black focus rect around the active
    // category; keep the colored selection highlight without that outline.
    nav->setItemDelegate(new NoFocusRectDelegate(nav));
    nav->addItem(new QListWidgetItem(uiIcon(UiIcons::Kind::Palette, m_theme),
                                     T("settings.category.general")));
    nav->addItem(new QListWidgetItem(uiIcon(UiIcons::Kind::Shield, m_theme),
                                     T("settings.category.security")));
    nav->addItem(new QListWidgetItem(uiIcon(UiIcons::Kind::Cloud, m_theme),
                                     T("settings.category.sync")));
    nav->addItem(new QListWidgetItem(uiIcon(UiIcons::Kind::Key, m_theme),
                                     T("settings.category.shortcuts")));

    auto *stack = new QStackedWidget(page);
    stack->setObjectName("settingsStack");
    auto makeCard = []() {
        auto *card = new QFrame;
        card->setObjectName("card");
        auto *form = new QVBoxLayout(card);
        form->setContentsMargins(32, 28, 32, 32);
        form->setSpacing(14);
        return qMakePair(card, form);
    };

    // General: language, theme and animations.
    auto general = makeCard();
    addSectionTitle(general.second, UiIcons::Kind::Palette, m_theme,
                    T("settings.section.appearance"));
    auto *languageRow = new QHBoxLayout;
    languageRow->addWidget(newLabel(T("common.language")));
    auto *languageCombo = new QComboBox(general.first);
    fillLanguageCombo(languageCombo);
    languageRow->addWidget(languageCombo, 1);
    general.second->addLayout(languageRow);

    auto *themeRow = new QHBoxLayout;
    themeRow->addWidget(newLabel(T("settings.theme")));
    auto *themeCombo = new QComboBox(general.first);
    themeCombo->addItem(T("settings.themeLight"), QStringLiteral("light"));
    themeCombo->addItem(T("settings.themeDark"), QStringLiteral("dark"));
    themeCombo->setCurrentIndex(themeCombo->findData(m_theme));
    connect(themeCombo, QOverload<int>::of(&QComboBox::activated),
            this, &MainWindow::onThemeChanged);
    themeRow->addWidget(themeCombo, 1);
    general.second->addLayout(themeRow);

    auto *animationsRow = new QHBoxLayout;
    animationsRow->addWidget(newLabel(T("settings.animations")));
    animationsRow->addStretch();
    auto *animationsSwitch = new MSwitch(general.first,
                                         m_theme == QStringLiteral("dark"));
    animationsSwitch->setChecked(m_animationsEnabled);
    animationsSwitch->setAnimationsEnabled(m_animationsEnabled);
    connect(animationsSwitch, &QAbstractButton::toggled,
            this, &MainWindow::onAnimationsToggled);
    animationsRow->addWidget(animationsSwitch);
    general.second->addLayout(animationsRow);
    general.second->addStretch();
    stack->addWidget(general.first);

    // Security: privacy timers, sign-in and cloud password.
    auto security = makeCard();
    addSectionTitle(security.second, UiIcons::Kind::Shield, m_theme,
                    T("settings.section.privacy"));
    auto *lockRow = new QHBoxLayout;
    lockRow->addWidget(newLabel(T("settings.autoLock")));
    auto *lockSpin = new QSpinBox(security.first);
    lockSpin->setRange(0, 120);
    lockSpin->setSuffix(QStringLiteral(" ") + T("settings.minutes"));
    lockSpin->setSpecialValueText(T("settings.disabled"));
    lockSpin->setValue(m_autoLockMinutes);
    connect(lockSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onAutoLockChanged);
    lockRow->addWidget(lockSpin, 1);
    security.second->addLayout(lockRow);

    auto *clipboardRow = new QHBoxLayout;
    clipboardRow->addWidget(newLabel(T("settings.clipboard")));
    auto *clipboardSpin = new QSpinBox(security.first);
    clipboardSpin->setRange(0, 300);
    clipboardSpin->setSuffix(QStringLiteral(" ") + T("settings.seconds"));
    clipboardSpin->setSpecialValueText(T("settings.disabled"));
    clipboardSpin->setValue(m_clipboardTimeoutSeconds);
    connect(clipboardSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onClipboardTimeoutChanged);
    clipboardRow->addWidget(clipboardSpin, 1);
    security.second->addLayout(clipboardRow);

    addSectionTitle(security.second, UiIcons::Kind::Key, m_theme,
                    T("settings.section.access"));
    auto *methodRow = new QHBoxLayout;
    methodRow->addWidget(newLabel(T("settings.signInMethod")));
    auto *methodCombo = new QComboBox(security.first);
    methodCombo->addItem(T("unlock.none"), static_cast<int>(SignInMethod::None));
    methodCombo->addItem(T("unlock.windowsHello"), static_cast<int>(SignInMethod::Hello));
    methodCombo->addItem(T("unlock.pin"), static_cast<int>(SignInMethod::Pin));
    methodCombo->setCurrentIndex(methodCombo->findData(
        static_cast<int>(currentUnlockMethod())));
    connect(methodCombo, QOverload<int>::of(&QComboBox::activated),
            this, &MainWindow::onSignInMethodChanged);
    methodRow->addWidget(methodCombo, 1);
    security.second->addLayout(methodRow);

    auto *cloudButton = newButton(T("settings.cloudChange"), "tonal",
                                  security.first);
    cloudButton->setIcon(uiIcon(UiIcons::Kind::Cloud, m_theme));
    cloudButton->setIconSize(QSize(18, 18));
    connect(cloudButton, &QPushButton::clicked, this, &MainWindow::onSettingsCloud);
    security.second->addWidget(cloudButton);

    auto *logoutButton = newButton(T("common.logout"), "outlined",
                                   security.first);
    logoutButton->setIcon(uiIcon(UiIcons::Kind::Exit, m_theme));
    logoutButton->setIconSize(QSize(18, 18));
    connect(logoutButton, &QPushButton::clicked, this, &MainWindow::onLogout);
    security.second->addWidget(logoutButton);
    security.second->addStretch();
    stack->addWidget(security.first);

    // Synchronization.
    auto syncCard = makeCard();
    addSectionTitle(syncCard.second, UiIcons::Kind::Cloud, m_theme,
                    T("settings.section.synchronization"));
    auto *syncRow = new QHBoxLayout;
    syncRow->addWidget(newLabel(T("settings.syncInterval")));
    auto *syncSpin = new QSpinBox(syncCard.first);
    syncSpin->setRange(1, 120);
    syncSpin->setSuffix(QStringLiteral(" ") + T("settings.minutes"));
    syncSpin->setValue(m_syncIntervalMinutes);
    connect(syncSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onSyncIntervalChanged);
    syncRow->addWidget(syncSpin, 1);
    syncCard.second->addLayout(syncRow);
    syncCard.second->addStretch();
    stack->addWidget(syncCard.first);

    // Keyboard shortcuts.
    auto shortcuts = makeCard();
    addSectionTitle(shortcuts.second, UiIcons::Kind::Key, m_theme,
                    T("settings.category.shortcuts"));
    auto addShortcut = [](QVBoxLayout *form, const QString &label,
                          const QString &keys) {
        auto *row = new QHBoxLayout;
        row->addWidget(newLabel(label));
        row->addStretch();
        row->addWidget(newLabel(keys, "shortcut"));
        form->addLayout(row);
    };
    addShortcut(shortcuts.second, T("vault.addEntry"), QStringLiteral("Ctrl+N"));
    addShortcut(shortcuts.second, T("vault.editEntry"),
                QStringLiteral("Ctrl+E / F2"));
    addShortcut(shortcuts.second, T("context.details"), QStringLiteral("Enter"));
    addShortcut(shortcuts.second, T("common.copy"), QStringLiteral("Ctrl+Shift+C"));
    addShortcut(shortcuts.second, T("vault.deleteEntry"), QStringLiteral("Del"));
    addShortcut(shortcuts.second, T("vault.syncNow"),
                QStringLiteral("Ctrl+S / F5"));
    addShortcut(shortcuts.second, T("common.lock"), QStringLiteral("Ctrl+L"));
    addShortcut(shortcuts.second, T("common.settings"), QStringLiteral("Ctrl+,"));
    addShortcut(shortcuts.second, T("vault.searchPlaceholder"),
                QStringLiteral("Ctrl+F"));
    addShortcut(shortcuts.second, T("groups.title"), QStringLiteral("Ctrl+G"));
    shortcuts.second->addStretch();
    stack->addWidget(shortcuts.first);

    auto *scroll = new QScrollArea(page);
    scroll->setObjectName("settingsScroll");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(stack);

    main->addWidget(nav);
    main->addWidget(scroll, 1);
    outer->addLayout(main, 1);
    connect(nav, &QListWidget::currentRowChanged,
            stack, &QStackedWidget::setCurrentIndex);
    nav->setCurrentRow(0);

    auto *buttons = newButtonRow();
    buttons->addStretch();
    auto *doneButton = newButton(T("common.back"), "primary", page);
    doneButton->setIcon(UiIcons::icon(
        UiIcons::Kind::Back,
        UiIcons::onAccent(m_theme == QStringLiteral("dark"))));
    doneButton->setIconSize(QSize(18, 18));
    connect(doneButton, &QPushButton::clicked, this, &MainWindow::onSettingsBack);
    buttons->addWidget(doneButton);
    outer->addLayout(buttons);

    m_messageLabel = addMessageLabel(outer);
    addPage(page);
}

void MainWindow::onUnlockHello()
{
    m_setupFromSettings = false;
    m_unlockPurpose = UnlockPurpose::Setup;
    beginHello(true);
}

void MainWindow::onUnlockPinChoice()
{
    m_setupFromSettings = false;
    m_unlockPurpose = UnlockPurpose::Setup;
    showPinPage(UnlockPurpose::Setup);
}

void MainWindow::onUnlockSkip()
{
    setUnlockPromptSkipped(true);
    finishInitialSetup();
}

void MainWindow::onQuickUnlock()
{
    if (m_accountId.isEmpty() && !loadLocalAccountForUnlock()) {
        showError(T("error.db"));
        return;
    }
    const SignInMethod method = currentUnlockMethod();
    if (method == SignInMethod::Hello) {
        m_unlockPurpose = UnlockPurpose::Unlock;
        beginHello(false);
    } else if (method == SignInMethod::Pin) {
        m_unlockPurpose = UnlockPurpose::Unlock;
        showPinPage(UnlockPurpose::Unlock);
    } else {
        showError(T("unlock.notConfigured"));
    }
}

void MainWindow::onPinSubmit()
{
    const QString pin = m_pinEdit ? m_pinEdit->text().trimmed() : QString();
    if (pin.size() < 4) {
        setPageMessage(T("unlock.pinShort"), true);
        return;
    }
    for (const QChar &character : pin) {
        if (!character.isDigit()) {
            setPageMessage(T("unlock.pinDigits"), true);
            return;
        }
    }
    if (m_unlockPurpose == UnlockPurpose::Setup
        && (!m_pinConfirmEdit || m_pinConfirmEdit->text() != pin)) {
        setPageMessage(T("cloud.mismatch"), true);
        return;
    }
    beginPin(m_unlockPurpose == UnlockPurpose::Setup);
}

void MainWindow::onPinBack()
{
    if (m_unlockPurpose == UnlockPurpose::Setup && m_setupFromSettings) {
        m_setupFromSettings = false;
        showSettingsPage();
    } else if (m_unlockPurpose == UnlockPurpose::Setup) {
        showUnlockSetupPage();
    } else {
        showWelcomePage();
    }
}

void MainWindow::onOpenSettings()
{
    showSettingsPage();
}

void MainWindow::onSettingsBack()
{
    showVaultPage();
}

void MainWindow::onLogout()
{
    if (QMessageBox::question(this, T("common.logout"),
                              T("common.logoutConfirm"),
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) != QMessageBox::Yes) {
        return;
    }

    ++m_requestToken;
    m_syncTimer.stop();
    m_lockTimer.stop();
    m_clipboardTimer.stop();
    m_clipboardTickTimer.stop();
    onClearClipboard();

    // Delete records and account metadata from the local encrypted store.
    QString dbError;
    if (!m_store.clearVault(&dbError)) {
        showError(T("error.db"));
        return;
    }

    // Remove device-bound unlock keys and the remembered account id.
    m_settings.remove(QStringLiteral("unlock"));
    m_settings.remove(QStringLiteral("device.accountId"));
    m_settings.sync();

    m_masterKey.fill('\0');
    m_wrapSalt.clear();
    m_accountId.clear();
    m_meta = AccountMeta();
    m_entries.clear();
    m_selectedGroup.clear();
    m_pending = Bip39::Generated();
    m_seedWords.clear();
    m_verifyPositions.clear();
    m_verifyInputs.clear();
    m_restoreText.clear();
    m_cloudPassword.clear();
    m_cloudConfirm.clear();
    m_cloudEnabled = false;
    m_hasCloudPassword = false;
    m_cloudMode = CloudMode::Setup;
    m_flow = Flow::None;
    m_reveal = false;
    m_syncInFlight = false;
    m_syncPending = false;
    m_setupFromSettings = false;
    m_unlockPurpose = UnlockPurpose::Setup;

    showWelcomePage();
}

void MainWindow::onThemeChanged(int index)
{
    auto *combo = qobject_cast<QComboBox *>(sender());
    if (!combo) {
        return;
    }
    m_theme = combo->itemData(index).toString();
    if (m_theme != QStringLiteral("dark")) {
        m_theme = QStringLiteral("light");
    }
    m_settings.setValue(QStringLiteral("ui.theme"), m_theme);
    m_settings.sync();
    applyTheme();
    if (m_page == Page::Settings) {
        // The combo box is still emitting 'activated'; rebuild on the next
        // event loop turn so its widget is not deleted while emitting.
        QTimer::singleShot(0, this, [this]() { showSettingsPage(); });
    }
}

void MainWindow::onAnimationsToggled(bool checked)
{
    m_animationsEnabled = checked;
    MaterialButton::setRipplesEnabled(checked);
    if (!checked) {
        stopPulse(m_syncDot, m_syncPulse);
        stopPulse(m_messageLabel, m_messagePulse);
        if (m_syncSpin) {
            m_syncSpin->stop();
        }
        if (m_syncButton) {
            m_syncButton->setIconRotation(0.0);
        }
    }
    m_settings.setValue(QStringLiteral("ui.animations"), checked);
    m_settings.sync();
}

void MainWindow::onSyncIntervalChanged(int value)
{
    m_syncIntervalMinutes = qBound(1, value, 120);
    m_settings.setValue(QStringLiteral("sync.intervalMinutes"), m_syncIntervalMinutes);
    m_settings.sync();
    applyTimerSettings();
}

void MainWindow::onAutoLockChanged(int value)
{
    m_autoLockMinutes = qBound(0, value, 120);
    m_settings.setValue(QStringLiteral("privacy.autoLockMinutes"), m_autoLockMinutes);
    m_settings.sync();
    applyTimerSettings();
}

void MainWindow::onClipboardTimeoutChanged(int value)
{
    m_clipboardTimeoutSeconds = qBound(0, value, 300);
    m_settings.setValue(QStringLiteral("privacy.clipboardSeconds"),
                        m_clipboardTimeoutSeconds);
    m_settings.sync();
}

void MainWindow::onSignInMethodChanged(int index)
{
    auto *combo = qobject_cast<QComboBox *>(sender());
    if (!combo) {
        return;
    }
    const SignInMethod desired =
        static_cast<SignInMethod>(combo->itemData(index).toInt());
    const SignInMethod current = currentUnlockMethod();
    if (desired == current) {
        return;
    }

    if (desired == SignInMethod::None) {
        clearUnlockData();
        setPageMessage(T("unlock.disabled"));
        return;
    }

    m_setupFromSettings = true;
    m_unlockPurpose = UnlockPurpose::Setup;
    if (desired == SignInMethod::Hello) {
        if (!m_helloSupported) {
            combo->setCurrentIndex(combo->findData(static_cast<int>(current)));
            showError(T("unlock.helloUnavailable"));
            m_setupFromSettings = false;
            return;
        }
        beginHello(true);
    } else {
        showPinPage(UnlockPurpose::Setup);
    }
}

void MainWindow::onSettingsCloud()
{
    m_cloudMode = CloudMode::Change;
    m_cloudEnabled = m_hasCloudPassword;
    m_cloudPassword.clear();
    m_cloudConfirm.clear();
    showCloudPage();
}

