#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace Bip39 {

struct Generated {
    QString mnemonic;   // 12 English words
    QByteArray seed;    // 64 bytes, PBKDF2-HMAC-SHA512
    QByteArray masterKey; // 32 bytes, domain-separated from seed
    QString accountId;  // hex HMAC-SHA256(masterKey, "account-id")
};

// Reads resources/english.txt (one word per line, 2048 lines).
bool loadWordlist(const QString &path, QString *error = nullptr);
bool isWordlistLoaded();

// 12 words (128-bit entropy + 4-bit checksum). 24 words also supported.
Generated generate(int wordCount = 12);

bool validate(const QString &mnemonic, QString *error = nullptr);
QByteArray seedFromMnemonic(const QString &mnemonic,
                            const QString &passphrase = QString());
QByteArray masterKeyFromSeed(const QByteArray &seed);
QString accountIdFromMasterKey(const QByteArray &masterKey);

QString normalize(const QString &mnemonic);
QStringList words(const QString &mnemonic);

} // namespace Bip39
