#include "Bip39.h"
#include "I18n.h"
#include "Icons.h"
#include "MainWindow.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QSettings>
#include <QStringList>
#include <QtGlobal>

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);
#endif

    QApplication app(argc, argv);
    // Keep the existing settings namespace so saved vault/device data is not
    // lost, but present the new product name everywhere in the OS shell.
    app.setOrganizationName(QStringLiteral("PassVault"));
    app.setApplicationName(QStringLiteral("PassVault"));
    app.setApplicationDisplayName(QStringLiteral("PSMgr"));
    app.setWindowIcon(AppLogo::icon());

    const QString appDir = QCoreApplication::applicationDirPath();
    const QString i18nDir = QDir(appDir).filePath(QStringLiteral("resources/i18n"));

    auto loadTranslations = [&i18nDir](const QString &preferred) {
        QString error;
        if (I18n::instance().load(preferred, i18nDir, &error)) {
            return;
        }
        if (preferred != QStringLiteral("en")) {
            error.clear();
            I18n::instance().load(QStringLiteral("en"), i18nDir, &error);
        }
    };

    QSettings settings;
    const QString savedLanguage =
        settings.value(QStringLiteral("language"), QStringLiteral("en")).toString();

    const QStringList candidates = {
        QDir(appDir).filePath(QStringLiteral("resources/english.txt")),
        QDir::current().filePath(QStringLiteral("resources/english.txt")),
        QDir(appDir).filePath(QStringLiteral("english.txt"))
    };

    QString wordlistPath;
    for (const QString &candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            wordlistPath = candidate;
            break;
        }
    }

    QString wordlistError;
    const bool wordlistOk = !wordlistPath.isEmpty()
                            && Bip39::loadWordlist(wordlistPath, &wordlistError);
    loadTranslations(savedLanguage);

    if (!wordlistOk) {
        QMessageBox::critical(nullptr, I18n::instance().t(QStringLiteral("app.title")),
                              I18n::instance().t(QStringLiteral("error.noWordlist")));
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
