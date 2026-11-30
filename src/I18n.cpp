#include "I18n.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>

namespace {

using TranslationTable = QHash<QString, QString>;

TranslationTable &table(const QString &language)
{
    static QHash<QString, TranslationTable> tables;
    return tables[language];
}

bool readTranslationFile(const QString &path, TranslationTable *output, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) {
            *error = QString("Cannot open translation file '%1': %2")
                         .arg(path, file.errorString());
        }
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        if (error) {
            *error = QString("Invalid translation file '%1': %2")
                         .arg(path, parseError.errorString());
        }
        return false;
    }
    if (!document.isObject()) {
        if (error)
            *error = QString("Translation file '%1' must contain a JSON object").arg(path);
        return false;
    }

    const QJsonObject object = document.object();
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (!it.value().isString()) {
            if (error) {
                *error = QString("Translation for '%1' in '%2' is not a string")
                             .arg(it.key(), path);
            }
            return false;
        }
        output->insert(it.key(), it.value().toString());
    }
    return true;
}

} // namespace

I18n &I18n::instance()
{
    static I18n translator;
    return translator;
}

I18n::I18n() = default;

bool I18n::load(const QString &languageCode, const QString &directory, QString *error)
{
    if (error)
        error->clear();

    const QString code = languageCode.isEmpty() ? QStringLiteral("en") : languageCode;
    const QDir dir(directory);

    TranslationTable merged;
    if (code != QLatin1String("en")) {
        TranslationTable english;
        QString englishError;
        // English is only a fallback base; missing keys stay untranslated.
        if (!readTranslationFile(dir.filePath(QStringLiteral("en.json")),
                                 &english, &englishError)) {
            english.clear();
        }
        merged = english;
    }

    TranslationTable requested;
    if (!readTranslationFile(dir.filePath(code + QStringLiteral(".json")),
                             &requested, error)) {
        return false;
    }
    for (auto it = requested.constBegin(); it != requested.constEnd(); ++it)
        merged.insert(it.key(), it.value());

    table(code) = merged;
    m_directory = directory;
    setLanguage(code);
    return true;
}

void I18n::setLanguage(const QString &code)
{
    m_language = code.isEmpty() ? QStringLiteral("en") : code;
    m_keys = table(m_language).keys();
    emit languageChanged();
}

QString I18n::t(const QString &key) const
{
    return table(m_language).value(key, key);
}

QString I18n::language() const
{
    return m_language;
}

QStringList I18n::languages() const
{
    return QStringList({QStringLiteral("en"), QStringLiteral("ua"),
                        QStringLiteral("ru"), QStringLiteral("el"),
                        QStringLiteral("pl")});
}
