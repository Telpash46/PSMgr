#pragma once

#include "ApiClient.h"
#include "Bip39.h"
#include "LocalStore.h"
#include "Models.h"
#include "UpdateManager.h"

#include <QByteArray>
#include <QFutureWatcher>
#include <QList>
#include <QPoint>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QWidget>

class QAction;
class QComboBox;
class QEvent;
class QFrame;
class QLabel;
class QMenu;
class QMenuBar;
class QLineEdit;
class QModelIndex;
class QMouseEvent;
class QProgressBar;
class QPropertyAnimation;
class QProgressDialog;
class QPushButton;
class QSpinBox;
class QSplitter;
class QStackedWidget;
class QToolButton;
class QTreeWidgetItem;
class EntryTableWidget;
class GroupTreeWidget;
class RotatingIconButton;
class VerticalTextButton;

struct UnlockSetupResult
{
    bool ok = false;
    QString error;
    QString method;
    QByteArray challenge;
    QByteArray salt;
    QByteArray nonce;
    QByteArray cipher;
    QByteArray derivedKey;
    int token = 0;
};

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void onLanguageComboActivated(int index);
    void onLanguageChanged();
    void onStartCreate();
    void onStartRestore();
    void onCopyPhrase();
    void onSeedSaved();
    void onRestoreSeed();
    void onVerify();
    void onCloudContinue();
    void onCloudSkip();
    void onSyncNow();
    void onLockVault();
    void onNewEntry();
    void onEditEntry();
    void onDeleteEntry();
    void onGeneratePassword();
    void onToggleReveal();
    void onCopySelectedPassword();
    void onOpenDetails();
    void onCellDoubleClicked(const QModelIndex &index);
    void onTableContextMenu(const QPoint &position);
    void focusSearch();
    void focusGroups();
    void onSearchChanged(const QString &text);
    void onGroupSelectionChanged();

    void onUnlockHello();
    void onUnlockPinChoice();
    void onUnlockSkip();
    void onQuickUnlock();
    void onPinSubmit();
    void onPinBack();
    void onOpenSettings();
    void onSettingsBack();
    void onLogout();
    void onVaultSplitterMoved(int pos, int index);
    void onThemeChanged(int index);
    void onAnimationsToggled(bool checked);
    void onSyncIntervalChanged(int value);
    void onAutoLockChanged(int value);
    void onClipboardTimeoutChanged(int value);
    void onSignInMethodChanged(int index);
    void onSettingsCloud();
    void onClearClipboard();
    void checkForUpdates();
    void onUpdateCheckFinished(bool available, const UpdateInfo &info,
                               const QString &error, bool manual);
    void onUpdateProgress(qint64 received, qint64 total);
    void onUpdateInstallPrepared(const QString &error);

private:
    enum class Page {
        Welcome,
        Create,
        Restore,
        Verify,
        Cloud,
        UnlockSetup,
        PinSetup,
        PinUnlock,
        Locked,
        Settings,
        Vault
    };
    enum class Flow { None, Create, Restore };
    enum class CloudMode { Setup, Unlock, Change };
    enum class UnlockPurpose { Setup, Unlock };
    enum class SignInMethod { None, Hello, Pin };

    void buildUi();
    void buildMenuBar();
    void clearPage();
    void addPage(QWidget *page);
    void rebuildCurrentPage();

    void showWelcomePage();
    void showCreatePage();
    void showRestorePage();
    void showVerifyPage();
    void showCloudPage();
    void showUnlockSetupPage();
    void showPinPage(UnlockPurpose purpose);
    void showLockedPage();
    void showSettingsPage();
    void showVaultPage();
    QFrame *buildVaultToolbar();
    QFrame *buildToolRail();
    QFrame *buildGroupPane();
    QFrame *buildStatusBar();
    QFrame *buildEntryListPane();
    void showAppMenu(QPushButton *anchor);

    void fillLanguageCombo(QComboBox *combo);

    void prepareVerification();
    void restoreAccountLookup();
    void requestCloudUnlock();
    void applyCloudChange();

    AccountMeta makeMeta(const QString &verifier, const QByteArray &wrapped,
                         const QByteArray &salt) const;
    void saveAccountAndUpload(const AccountMeta &meta);
    void finishInitialSetup();
    void openVault();

    void showError(const QString &message);
    void setPageMessage(const QString &text, bool isError = false);
    bool validResponse(int token, Page expectedPage) const;
    QString apiError(const QString &error) const;

    bool execEntryDialog(VaultEntry *entry);
    bool saveEntry(const VaultEntry &entry);
    void reloadEntries();
    void normalizeLegacyGroups();
    void refreshTable();
    void moveEntryToGroup(const QString &id, const QString &group);
    void rebuildGroupTree();
    void updateGroupPaneMode();
    QString selectedGroup() const;
    void showEntryDetails(const VaultEntry &entry);
    const VaultEntry *selectedEntry() const;
    void copyCellValue(const QModelIndex &index);
    void updateVaultActions();
    void updateRevealButton();
    static QString makeRandomPassword(int length = 20, bool symbols = true,
                                      bool numbers = true);

    void fetchRemote(int token);
    void finishSync(bool ok, const QString &error = QString());
    void syncAfterEdit();
    void setSyncState(const QString &state, const QString &text);
    void updateLastSyncLabel();

    void loadSettings();
    void applyTheme();
    void applyTimerSettings();
    void copySecret(const QString &text);
    void updateClipboardProgress();

    void animateStaggered(const QList<QWidget *> &widgets);
    void startPulse(QWidget *widget, QPropertyAnimation *&animation,
                    qreal from, qreal to);
    void stopPulse(QWidget *widget, QPropertyAnimation *&animation);

    QString unlockKeyPrefix();
    SignInMethod currentUnlockMethod() const;
    UnlockSetupResult loadUnlockData() const;
    bool unlockPromptSkipped() const;
    void setUnlockPromptSkipped(bool skipped);
    void saveUnlockData(const UnlockSetupResult &result);
    void clearUnlockData();
    void beginHello(bool setup);
    void handleHelloResult(const UnlockSetupResult &result);
    void beginPin(bool setup);
    void handlePinResult(const UnlockSetupResult &result);
    void unlockWithDerivedKey(const QByteArray &key, bool setup,
                              const UnlockSetupResult &result);
    bool loadLocalAccountForUnlock();
    void rememberDeviceAccount();

    QSettings m_settings;
    ApiClient m_api;
    UpdateManager m_update;
    LocalStore m_store;
    QTimer m_syncTimer;
    QTimer m_lockTimer;
    QTimer m_clipboardTimer;
    QTimer m_clipboardTickTimer;
    QString m_clipboardValue;

    QStackedWidget *m_stack = nullptr;
    QMenuBar *m_menuBar = nullptr;
    QMenu *m_appMenu = nullptr;
    QProgressDialog *m_updateProgress = nullptr;
    QLabel *m_messageLabel = nullptr;

    QLineEdit *m_pinEdit = nullptr;
    QLineEdit *m_pinConfirmEdit = nullptr;

    QLineEdit *m_search = nullptr;
    EntryTableWidget *m_table = nullptr;
    QSplitter *m_vaultSplitter = nullptr;
    QFrame *m_groupPane = nullptr;
    QLabel *m_groupTitle = nullptr;
    VerticalTextButton *m_collapsedGroups = nullptr;
    GroupTreeWidget *m_groupTree = nullptr;
    RotatingIconButton *m_syncButton = nullptr;
    QPropertyAnimation *m_syncSpin = nullptr;
    QLabel *m_syncDot = nullptr;
    QLabel *m_syncLabel = nullptr;
    QLabel *m_lastSyncLabel = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QLabel *m_countLabel = nullptr;
    QFrame *m_statusBar = nullptr;
    QLabel *m_clipboardLabel = nullptr;
    QProgressBar *m_clipboardProgress = nullptr;
    QAction *m_revealAction = nullptr;
    QAction *m_editAction = nullptr;
    QAction *m_deleteAction = nullptr;
    QAction *m_copyAction = nullptr;
    QString m_selectedGroup;

    Page m_page = Page::Welcome;
    Flow m_flow = Flow::None;
    CloudMode m_cloudMode = CloudMode::Setup;
    UnlockPurpose m_unlockPurpose = UnlockPurpose::Setup;

    QByteArray m_masterKey;
    QByteArray m_wrapSalt;
    QString m_accountId;
    AccountMeta m_meta;

    Bip39::Generated m_pending;
    QStringList m_seedWords;
    QString m_restoreText;
    QList<int> m_verifyPositions;
    QStringList m_verifyInputs;

    bool m_cloudEnabled = false;
    bool m_hasCloudPassword = false;
    QString m_cloudPassword;
    QString m_cloudConfirm;

    QList<VaultEntry> m_entries;
    bool m_reveal = false;
    bool m_syncInFlight = false;
    bool m_syncPending = false;
    int m_requestToken = 0;

    bool m_animationsEnabled = true;
    QString m_theme = QStringLiteral("light");
    int m_syncIntervalMinutes = 1;
    int m_autoLockMinutes = 5;
    int m_clipboardTimeoutSeconds = 30;
    bool m_helloSupported = false;
    bool m_setupFromSettings = false;

    QFutureWatcher<UnlockSetupResult> m_unlockWatcher;

    QPropertyAnimation *m_syncPulse = nullptr;
    QPropertyAnimation *m_messagePulse = nullptr;
};
