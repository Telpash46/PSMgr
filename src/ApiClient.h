#pragma once

#include "Models.h"

#include <QHostAddress>
#include <QObject>
#include <QList>
#include <QString>
#include <functional>

class QNetworkAccessManager;
class QNetworkReply;

using AccountCallback = std::function<void(bool ok, const AccountMeta &meta,
                                           bool hasCloudPassword,
                                           const QString &error)>;
using OkCallback = std::function<void(bool ok, const QString &error)>;
using RecordsCallback = std::function<void(bool ok,
                                           const QList<ServerRecord> &records,
                                           qint64 serverTime,
                                           const QString &error)>;

class ApiClient : public QObject {
    Q_OBJECT
public:
    explicit ApiClient(QObject *parent = nullptr);
    ~ApiClient() override;

    void setBaseUrl(const QString &url);
    QString baseUrl() const;
    void setTimeoutMs(int ms);

    // GET /api/account?id=...  (header X-Verifier is optional)
    void getAccount(const QString &accountId, const QString &verifier,
                    const AccountCallback &callback);

    // PUT /api/account
    void putAccount(const AccountMeta &meta, const OkCallback &callback);

    // GET /api/records?since=... (header X-Account-Id)
    void getRecords(const QString &accountId, qint64 since,
                    const RecordsCallback &callback);

    // POST /api/records { records: [...] } (header X-Account-Id)
    void postRecords(const QString &accountId,
                     const QList<ServerRecord> &records,
                     const OkCallback &callback);

private:
    QNetworkReply *request(const QString &method, const QString &path,
                           const QByteArray &body, const QString &accountId,
                           const QString &verifier);
    QHostAddress selectReachableAddress(const QString &host, int port);

    QNetworkAccessManager *m_manager = nullptr;
    QString m_baseUrl = "https://api.psmgr.pp.ua";
    int m_timeoutMs = 10000;

    // Cloudflare exposes several A records and some of them can be
    // unreachable from a particular network. Remember the one that connects.
    QString m_probeHost;
    QHostAddress m_probeAddress;
};
