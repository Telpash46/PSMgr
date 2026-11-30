#pragma once

#include "Models.h"

#include <QObject>
#include <QList>
#include <QString>

class QSqlDatabase;

// Local encrypted cache. It stores only ciphertext rows plus the wrapped key;
// neither the seed nor the master key is ever written to disk.
class LocalStore : public QObject {
    Q_OBJECT
public:
    explicit LocalStore(const QString &dbPath, QObject *parent = nullptr);
    ~LocalStore() override;

    bool open(QString *error = nullptr);
    bool hasAccount() const;

    bool saveAccount(const AccountMeta &meta, QString *error = nullptr);
    bool loadAccount(AccountMeta *meta, QString *error = nullptr);
    bool clearAccount(QString *error = nullptr);

    // Upsert rows that came from the server. Returns true if the row was
    // actually newer than the local copy (last-write-wins per record).
    bool applyRemoteRecord(const ServerRecord &record, QString *error = nullptr);
    bool saveLocalRecord(const ServerRecord &record, QString *error = nullptr);
    QList<ServerRecord> records() const;
    QList<ServerRecord> dirtyRecords() const;
    bool markSynced(const QString &recordId, QString *error = nullptr);

    qint64 lastSync() const;
    bool setLastSync(qint64 ms, QString *error = nullptr);

    bool clearVault(QString *error = nullptr);

private:
    QString m_dbPath;
    QString m_connectionName;
};
