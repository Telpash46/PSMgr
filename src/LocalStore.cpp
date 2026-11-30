#include "LocalStore.h"

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>
#include <QVariant>

namespace {

void setError(QString *error, const QString &message)
{
    if (error)
        *error = message;
}

bool putMetaValue(QSqlQuery *query, const QString &key, const QVariant &value,
                  QString *error)
{
    query->prepare(QStringLiteral("INSERT OR REPLACE INTO meta(key, value) "
                                  "VALUES(:key, :value)"));
    query->bindValue(QStringLiteral(":key"), key);
    query->bindValue(QStringLiteral(":value"), value);
    if (!query->exec()) {
        setError(error, query->lastError().text());
        return false;
    }
    return true;
}

bool upsertRecord(QSqlQuery *query, const ServerRecord &record, bool dirty,
                  QString *error)
{
    query->prepare(QStringLiteral("INSERT OR REPLACE INTO records"
                                  "(id, ciphertext, nonce, updated_at, deleted, dirty) "
                                  "VALUES(:id, :ciphertext, :nonce, :updated_at, :deleted, :dirty)"));
    query->bindValue(QStringLiteral(":id"), record.id);
    query->bindValue(QStringLiteral(":ciphertext"), record.ciphertext);
    query->bindValue(QStringLiteral(":nonce"), record.nonce);
    query->bindValue(QStringLiteral(":updated_at"), record.updatedAt);
    query->bindValue(QStringLiteral(":deleted"), record.deleted ? 1 : 0);
    query->bindValue(QStringLiteral(":dirty"), dirty ? 1 : 0);
    if (!query->exec()) {
        setError(error, query->lastError().text());
        return false;
    }
    return true;
}

QList<ServerRecord> selectRecords(QSqlDatabase *db, bool dirtyOnly)
{
    QList<ServerRecord> result;
    QSqlQuery query(*db);
    QString sql = QStringLiteral("SELECT id, ciphertext, nonce, updated_at, deleted "
                                 "FROM records");
    if (dirtyOnly)
        sql += QStringLiteral(" WHERE dirty = 1");
    sql += QStringLiteral(" ORDER BY updated_at");

    if (!query.exec(sql))
        return result;

    while (query.next()) {
        ServerRecord record;
        record.id = query.value(QStringLiteral("id")).toString();
        record.ciphertext = query.value(QStringLiteral("ciphertext")).toByteArray();
        record.nonce = query.value(QStringLiteral("nonce")).toByteArray();
        record.updatedAt = query.value(QStringLiteral("updated_at")).toLongLong();
        record.deleted = query.value(QStringLiteral("deleted")).toBool();
        result.append(record);
    }
    return result;
}

} // namespace

LocalStore::LocalStore(const QString &dbPath, QObject *parent)
    : QObject(parent),
      m_dbPath(dbPath),
      m_connectionName(QStringLiteral("PassVaultLocalStore-") +
                       QUuid::createUuid().toString(QUuid::WithoutBraces))
{
}

LocalStore::~LocalStore()
{
    if (QSqlDatabase::contains(m_connectionName))
        QSqlDatabase::removeDatabase(m_connectionName);
}

bool LocalStore::open(QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::contains(m_connectionName)
                          ? QSqlDatabase::database(m_connectionName, false)
                          : QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    if (db.isOpen())
        db.close();
    db.setDatabaseName(m_dbPath);
    if (!db.open()) {
        setError(error, QString("Cannot open database '%1': %2")
                            .arg(m_dbPath, db.lastError().text()));
        return false;
    }

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS meta ("
                                   "key TEXT PRIMARY KEY, value BLOB)"))) {
        setError(error, query.lastError().text());
        return false;
    }
    if (!query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS records ("
                                   "id TEXT PRIMARY KEY, ciphertext BLOB, nonce BLOB, "
                                   "updated_at INTEGER, deleted INTEGER, dirty INTEGER)"))) {
        setError(error, query.lastError().text());
        return false;
    }
    return true;
}

bool LocalStore::hasAccount() const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen())
        return false;

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT value FROM meta WHERE key = 'accountId'")))
        return false;
    if (!query.next())
        return false;
    return !query.value(0).toString().isEmpty();
}

bool LocalStore::saveAccount(const AccountMeta &meta, QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    bool ok = putMetaValue(&query, QStringLiteral("accountId"), meta.accountId, error) &&
              putMetaValue(&query, QStringLiteral("wrappedKey"), meta.wrappedKey, error) &&
              putMetaValue(&query, QStringLiteral("wrapSalt"), meta.wrapSalt, error) &&
              putMetaValue(&query, QStringLiteral("verifier"), meta.verifier, error) &&
              putMetaValue(&query, QStringLiteral("updatedAt"),
                           QString::number(meta.updatedAt), error);

    if (!ok || !db.commit()) {
        if (ok)
            setError(error, db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

bool LocalStore::loadAccount(AccountMeta *meta, QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT key, value FROM meta"))) {
        setError(error, query.lastError().text());
        return false;
    }

    AccountMeta loaded;
    while (query.next()) {
        const QString key = query.value(QStringLiteral("key")).toString();
        const QVariant value = query.value(QStringLiteral("value"));
        if (key == QLatin1String("accountId"))
            loaded.accountId = value.toString();
        else if (key == QLatin1String("wrappedKey"))
            loaded.wrappedKey = value.toByteArray();
        else if (key == QLatin1String("wrapSalt"))
            loaded.wrapSalt = value.toByteArray();
        else if (key == QLatin1String("verifier"))
            loaded.verifier = value.toString();
        else if (key == QLatin1String("updatedAt"))
            loaded.updatedAt = value.toLongLong();
    }

    if (loaded.accountId.isEmpty()) {
        setError(error, QStringLiteral("No local account found"));
        return false;
    }
    if (meta)
        *meta = loaded;
    return true;
}

bool LocalStore::clearAccount(QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    bool ok = query.exec(QStringLiteral("DELETE FROM meta"));
    if (!ok)
        setError(error, query.lastError().text());

    if (!ok || !db.commit()) {
        if (ok)
            setError(error, db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

bool LocalStore::applyRemoteRecord(const ServerRecord &record, QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("SELECT updated_at FROM records WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), record.id);
    if (!query.exec()) {
        setError(error, query.lastError().text());
        db.rollback();
        return false;
    }
    if (query.next() && query.value(QStringLiteral("updated_at")).toLongLong() >= record.updatedAt) {
        db.rollback();
        return false; // local copy is newer or the same age
    }

    bool ok = upsertRecord(&query, record, false, error);
    if (!ok || !db.commit()) {
        if (ok)
            setError(error, db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

bool LocalStore::saveLocalRecord(const ServerRecord &record, QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    bool ok = upsertRecord(&query, record, true, error);
    if (!ok || !db.commit()) {
        if (ok)
            setError(error, db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

QList<ServerRecord> LocalStore::records() const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen())
        return QList<ServerRecord>();
    return selectRecords(&db, false);
}

QList<ServerRecord> LocalStore::dirtyRecords() const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen())
        return QList<ServerRecord>();
    return selectRecords(&db, true);
}

bool LocalStore::markSynced(const QString &recordId, QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    query.prepare(QStringLiteral("UPDATE records SET dirty = 0 WHERE id = :id"));
    query.bindValue(QStringLiteral(":id"), recordId);
    bool ok = query.exec();
    if (!ok)
        setError(error, query.lastError().text());

    if (!ok || !db.commit()) {
        if (ok)
            setError(error, db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

qint64 LocalStore::lastSync() const
{
    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen())
        return 0;

    QSqlQuery query(db);
    if (!query.exec(QStringLiteral("SELECT value FROM meta WHERE key = 'lastSync'")))
        return 0;
    if (!query.next())
        return 0;
    return query.value(0).toLongLong();
}

bool LocalStore::setLastSync(qint64 ms, QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    bool ok = putMetaValue(&query, QStringLiteral("lastSync"),
                           QString::number(ms), error);
    if (!ok || !db.commit()) {
        if (ok)
            setError(error, db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}

bool LocalStore::clearVault(QString *error)
{
    if (error)
        error->clear();

    QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
    if (!db.isValid() || !db.isOpen()) {
        setError(error, QStringLiteral("Database is not open"));
        return false;
    }

    if (!db.transaction()) {
        setError(error, db.lastError().text());
        return false;
    }

    QSqlQuery query(db);
    bool ok = query.exec(QStringLiteral("DELETE FROM records"));
    if (ok)
        ok = query.exec(QStringLiteral("DELETE FROM meta"));
    if (!ok)
        setError(error, query.lastError().text());

    if (!ok || !db.commit()) {
        if (ok)
            setError(error, db.lastError().text());
        db.rollback();
        return false;
    }
    return true;
}
