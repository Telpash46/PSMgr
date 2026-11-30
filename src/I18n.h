#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

// Tiny JSON-based translator. No lrelease/qm step is needed: files live in
// resources/i18n/<code>.json and can be edited by hand.
class I18n : public QObject {
    Q_OBJECT
public:
    static I18n &instance();

    bool load(const QString &languageCode, const QString &directory,
              QString *error = nullptr);
    void setLanguage(const QString &code);

    QString t(const QString &key) const;
    QString language() const;
    QStringList languages() const;

signals:
    void languageChanged();

private:
    I18n();
    Q_DISABLE_COPY(I18n)

    QString m_language = "en";
    QString m_directory;
    QStringList m_keys;
};
