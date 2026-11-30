#pragma once

#include <QByteArray>
#include <QList>
#include <QMetaType>
#include <QString>
#include <cstdint>

// Plaintext entry. It is encrypted with the master key before it ever
// touches disk or the network.
struct VaultEntry {
    QString id;          // UUID v4
    QString service;
    QString login;
    QString password;
    QString note;
    QString group;        // KeePass-style group; empty means "All entries"
    qint64 updatedAt = 0; // Unix epoch, milliseconds (local clock)
    bool deleted = false; // tombstone for sync/merge
};

// Metadata needed to authenticate against the server and to unwrap the
// master key with the optional cloud password.
struct AccountMeta {
    QString accountId;      // hex, 64 chars: HMAC-SHA256(masterKey, "account-id")
    QByteArray wrappedKey;  // AES-256-GCM blob: nonce(12) || ciphertext || tag(16)
    QByteArray wrapSalt;    // scrypt salt
    QString verifier;       // hex SHA-256(scrypt(cloudPassword, wrapSalt)) or empty
    qint64 updatedAt = 0;
};

// Encrypted row as stored both locally (SQLite) and remotely (MySQL).
struct ServerRecord {
    QString id;
    QByteArray ciphertext;
    QByteArray nonce;
    qint64 updatedAt = 0;
    bool deleted = false;
};

Q_DECLARE_METATYPE(VaultEntry)
Q_DECLARE_METATYPE(AccountMeta)
Q_DECLARE_METATYPE(ServerRecord)
