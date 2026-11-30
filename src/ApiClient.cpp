#include "ApiClient.h"

#include "Crypto.h"

#include <QDateTime>
#include <QHostAddress>
#include <QHostInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTcpSocket>
#include <QUrl>

#include <type_traits>

namespace {

// Qt 6 does not define QNetworkRequest::HttpTimeoutAttribute; set it when the
// Qt version provides it and always use the supported transfer timeout too.
template <typename T, typename = void>
struct HasHttpTimeoutAttribute : std::false_type {};

template <typename T>
struct HasHttpTimeoutAttribute<T, std::void_t<decltype(T::HttpTimeoutAttribute)>>
    : std::true_type {};

template <typename Request>
void applyTimeout(Request *request, int timeoutMs)
{
    if constexpr (HasHttpTimeoutAttribute<Request>::value)
        request->setAttribute(Request::HttpTimeoutAttribute, timeoutMs);
    request->setTransferTimeout(timeoutMs);
}

// Returns an empty string for a successful 2xx reply.
QString replyError(QNetworkReply *reply, const QByteArray &body)
{
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() == QNetworkReply::NoError && status >= 200 && status < 300)
        return QString();

    QString message = reply->errorString();
    if (message.isEmpty())
        message = QStringLiteral("Network request failed");
    if (status > 0)
        message += QString(" (HTTP %1)").arg(status);

    const QString details = QString::fromUtf8(body).trimmed();
    if (!details.isEmpty())
        message += QStringLiteral(": ") + details.left(300);
    return message;
}

QJsonObject recordToJson(const ServerRecord &record)
{
    QJsonObject object;
    object.insert(QStringLiteral("id"), record.id);
    object.insert(QStringLiteral("ciphertext"), Crypto::toBase64(record.ciphertext));
    object.insert(QStringLiteral("nonce"), Crypto::toBase64(record.nonce));
    object.insert(QStringLiteral("updatedAt"), record.updatedAt);
    object.insert(QStringLiteral("deleted"), record.deleted);
    return object;
}

void parseRecordArray(const QJsonArray &array, QList<ServerRecord> *records)
{
    for (const QJsonValue &value : array) {
        if (!value.isObject())
            continue;

        const QJsonObject object = value.toObject();
        ServerRecord record;
        record.id = object.value(QStringLiteral("id")).toString();
        record.ciphertext = Crypto::fromBase64(object.value(QStringLiteral("ciphertext")).toString());
        record.nonce = Crypto::fromBase64(object.value(QStringLiteral("nonce")).toString());
        const QJsonValue updated = object.contains(QStringLiteral("updatedAt"))
                                       ? object.value(QStringLiteral("updatedAt"))
                                       : object.value(QStringLiteral("updated_at"));
        record.updatedAt = updated.toInteger();
        record.deleted = object.value(QStringLiteral("deleted")).toBool();
        records->append(record);
    }
}

} // namespace

ApiClient::ApiClient(QObject *parent)
    : QObject(parent), m_manager(new QNetworkAccessManager(this))
{
}

ApiClient::~ApiClient() = default;

void ApiClient::setBaseUrl(const QString &url)
{
    m_baseUrl = url.trimmed();
    while (m_baseUrl.endsWith(QLatin1Char('/')))
        m_baseUrl.chop(1);
    m_probeAddress = QHostAddress();
    m_probeHost.clear();
}

QString ApiClient::baseUrl() const
{
    return m_baseUrl;
}

void ApiClient::setTimeoutMs(int ms)
{
    m_timeoutMs = ms;
}

QHostAddress ApiClient::selectReachableAddress(const QString &host, int port)
{
    if (host.isEmpty())
        return QHostAddress();

    const QHostAddress literal(host);
    if (!literal.isNull())
        return literal;

    if (m_probeHost == host && !m_probeAddress.isNull())
        return m_probeAddress;

    const QHostInfo info = QHostInfo::fromName(host);
    for (const QHostAddress &address : info.addresses()) {
        QTcpSocket socket;
        socket.connectToHost(address, port);
        if (socket.waitForConnected(900)) {
            socket.abort();
            m_probeHost = host;
            m_probeAddress = address;
            return address;
        }
    }
    return QHostAddress();
}

QNetworkReply *ApiClient::request(const QString &method, const QString &path,
                                  const QByteArray &body, const QString &accountId,
                                  const QString &verifier)
{
    QUrl url(m_baseUrl + path);
    QNetworkRequest req(url);

    // The API hostname can resolve to several addresses, some unreachable from
    // certain networks. Probe them and connect to one that actually answers.
    // The original hostname stays in the Host header and is used for TLS
    // certificate verification; HTTP/1.1 avoids an edge-case 403 on the IP URL.
    const QString host = url.host();
    const QHostAddress address = selectReachableAddress(host, url.port(443));
    if (!address.isNull() && QHostAddress(host).isNull()) {
        QUrl directUrl = url;
        directUrl.setHost(address.toString());
        req.setUrl(directUrl);
        QByteArray hostHeader = host.toUtf8();
        if (url.port() != -1 && url.port() != 80 && url.port() != 443)
            hostHeader += ':' + QByteArray::number(url.port());
        req.setRawHeader("Host", hostHeader);
        req.setPeerVerifyName(host);
    }

    req.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    if (!accountId.isEmpty())
        req.setRawHeader("X-Account-Id", accountId.toUtf8());
    if (!verifier.isEmpty())
        req.setRawHeader("X-Verifier", verifier.toUtf8());
    applyTimeout(&req, m_timeoutMs);

    QNetworkReply *reply = m_manager->sendCustomRequest(req, method.toUtf8(), body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() != QNetworkReply::NoError) {
            // The cached address may have become unreachable; probe again next time.
            m_probeAddress = QHostAddress();
            m_probeHost.clear();
        }
    });
    return reply;
}

void ApiClient::getAccount(const QString &accountId, const QString &verifier,
                           const AccountCallback &callback)
{
    const QString encodedId = QString::fromLatin1(QUrl::toPercentEncoding(accountId));
    QNetworkReply *reply = request(QStringLiteral("GET"),
                                   QStringLiteral("/api/account?id=") + encodedId,
                                   QByteArray(), QString(), verifier);

    connect(reply, &QNetworkReply::finished, this, [reply, accountId, callback]() {
        const QByteArray body = reply->readAll();
        const QString error = replyError(reply, body);
        if (!error.isEmpty()) {
            callback(false, AccountMeta(), false, error);
            reply->deleteLater();
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
            callback(false, AccountMeta(), false,
                     QStringLiteral("Invalid account response: ") + parseError.errorString());
            reply->deleteLater();
            return;
        }

        const QJsonObject object = document.object();
        AccountMeta meta;
        meta.accountId = accountId;
        if (!object.value(QStringLiteral("wrapSalt")).isNull()) {
            meta.wrapSalt = Crypto::fromBase64(
                object.value(QStringLiteral("wrapSalt")).toString());
        }
        if (!object.value(QStringLiteral("wrappedKey")).isNull()) {
            meta.wrappedKey = Crypto::fromBase64(
                object.value(QStringLiteral("wrappedKey")).toString());
        }
        meta.updatedAt = object.value(QStringLiteral("updatedAt")).toInteger();
        const bool found = object.value(QStringLiteral("found")).toBool(true);
        bool hasCloudPassword = object.value(QStringLiteral("hasCloudPassword")).toBool();
        if (!found) {
            // A successful response can still mean "no account yet".
            meta = AccountMeta();
            meta.accountId = accountId;
            hasCloudPassword = false;
        }

        callback(true, meta, hasCloudPassword, QString());
        reply->deleteLater();
    });
}

void ApiClient::putAccount(const AccountMeta &meta, const OkCallback &callback)
{
    QJsonObject payload;
    payload.insert(QStringLiteral("accountId"), meta.accountId);
    payload.insert(QStringLiteral("wrappedKey"), Crypto::toBase64(meta.wrappedKey));
    payload.insert(QStringLiteral("wrapSalt"), Crypto::toBase64(meta.wrapSalt));
    payload.insert(QStringLiteral("verifier"), meta.verifier);

    const QByteArray body = QJsonDocument(payload).toJson(QJsonDocument::Compact);
    QNetworkReply *reply = request(QStringLiteral("PUT"), QStringLiteral("/api/account"),
                                   body, meta.accountId, QString());

    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        const QByteArray data = reply->readAll();
        const QString error = replyError(reply, data);
        callback(error.isEmpty(), error);
        reply->deleteLater();
    });
}

void ApiClient::getRecords(const QString &accountId, qint64 since,
                           const RecordsCallback &callback)
{
    const QString path = QStringLiteral("/api/records?since=") + QString::number(since);
    QNetworkReply *reply = request(QStringLiteral("GET"), path, QByteArray(), accountId, QString());

    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        const QByteArray body = reply->readAll();
        const QString error = replyError(reply, body);
        if (!error.isEmpty()) {
            callback(false, QList<ServerRecord>(), 0, error);
            reply->deleteLater();
            return;
        }

        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            callback(false, QList<ServerRecord>(), 0,
                     QStringLiteral("Invalid records response: ") + parseError.errorString());
            reply->deleteLater();
            return;
        }

        QJsonArray array;
        QJsonValue serverTimeValue;
        if (document.isObject()) {
            const QJsonObject object = document.object();
            array = object.value(QStringLiteral("records")).toArray();
            serverTimeValue = object.value(QStringLiteral("serverTime"));
            if (serverTimeValue.isObject())
                serverTimeValue = serverTimeValue.toObject().value(QStringLiteral("serverTime"));
        } else if (document.isArray()) {
            array = document.array();
        } else {
            callback(false, QList<ServerRecord>(), 0,
                     QStringLiteral("Invalid records response: expected an array"));
            reply->deleteLater();
            return;
        }

        QList<ServerRecord> records;
        parseRecordArray(array, &records);

        qint64 serverTime = QDateTime::currentMSecsSinceEpoch();
        if (serverTimeValue.isString()) {
            const qint64 parsed = serverTimeValue.toString().toLongLong();
            if (parsed > 0)
                serverTime = parsed;
        } else if (!serverTimeValue.isNull() && !serverTimeValue.isUndefined()) {
            const qint64 parsed = serverTimeValue.toInteger();
            if (parsed > 0)
                serverTime = parsed;
        }

        callback(true, records, serverTime, QString());
        reply->deleteLater();
    });
}

void ApiClient::postRecords(const QString &accountId,
                            const QList<ServerRecord> &records,
                            const OkCallback &callback)
{
    QJsonArray array;
    for (const ServerRecord &record : records)
        array.append(recordToJson(record));

    QJsonObject payload;
    payload.insert(QStringLiteral("records"), array);
    const QByteArray body = QJsonDocument(payload).toJson(QJsonDocument::Compact);

    QNetworkReply *reply = request(QStringLiteral("POST"), QStringLiteral("/api/records"),
                                   body, accountId, QString());

    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        const QByteArray data = reply->readAll();
        const QString error = replyError(reply, data);
        callback(error.isEmpty(), error);
        reply->deleteLater();
    });
}
