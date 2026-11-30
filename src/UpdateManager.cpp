#include "UpdateManager.h"

#include "AppVersion.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QUuid>
#include <QUrl>

#include <QtGlobal>
#include <cstring>

namespace {

QString replyError(QNetworkReply *reply, const QByteArray &body)
{
    const int status =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() == QNetworkReply::NoError && status >= 200
        && status < 300) {
        return QString();
    }

    QString message = reply->errorString();
    if (message.isEmpty()) {
        message = QStringLiteral("Network request failed");
    }
    if (status > 0) {
        message += QStringLiteral(" (HTTP %1)").arg(status);
    }
    const QString details = QString::fromUtf8(body).trimmed();
    if (!details.isEmpty()) {
        message += QStringLiteral(": ") + details.left(200);
    }
    return message;
}

bool isHexDigit(QChar ch)
{
    return ch.isDigit()
           || (ch >= QLatin1Char('a') && ch <= QLatin1Char('f'))
           || (ch >= QLatin1Char('A') && ch <= QLatin1Char('F'));
}

int leadingInt(const QString &value)
{
    int result = 0;
    for (QChar ch : value) {
        if (!ch.isDigit()) {
            break;
        }
        result = result * 10 + ch.digitValue();
    }
    return result;
}

const char *kInstallerScript = R"PS1(
param(
    [Parameter(Mandatory=$true)][string]$Zip,
    [Parameter(Mandatory=$true)][string]$Target,
    [Parameter(Mandatory=$true)][int]$ProcessId,
    [Parameter(Mandatory=$true)][string]$ExeName
)

$ErrorActionPreference = 'Stop'
$log = Join-Path $env:TEMP 'psmgr-update.log'
function Write-Log {
    param([string]$Message)
    Add-Content -LiteralPath $log -Value ((Get-Date).ToString('s') + ' ' + $Message)
}

$stage = $null
try {
    Write-Log 'PSMgr update started'

    for ($i = 0; $i -lt 120; $i++) {
        $running = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
        if (-not $running -or $running.ProcessName -ne 'PassVault') {
            break
        }
        Start-Sleep -Milliseconds 250
    }

    $stage = Join-Path $env:TEMP ('psmgr-update-stage-' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Path $stage -Force | Out-Null
    Expand-Archive -LiteralPath $Zip -DestinationPath $stage -Force

    $source = $stage
    if (-not (Test-Path -LiteralPath (Join-Path $source $ExeName))) {
        $candidate = Get-ChildItem -LiteralPath $stage -Directory | Where-Object {
            Test-Path -LiteralPath (Join-Path $_.FullName $ExeName)
        } | Select-Object -First 1
        if ($candidate) {
            $source = $candidate.FullName
        }
    }
    if (-not (Test-Path -LiteralPath (Join-Path $source $ExeName))) {
        throw "Updated executable not found in $Zip"
    }

    Get-ChildItem -LiteralPath $source -Recurse -Force | ForEach-Object {
        $relative = $_.FullName.Substring($source.Length).TrimStart([char]'\', [char]'/')
        $destination = Join-Path $Target $relative
        if ($_.PSIsContainer) {
            New-Item -ItemType Directory -Path $destination -Force | Out-Null
        } else {
            New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
            Copy-Item -LiteralPath $_.FullName -Destination $destination -Force
        }
    }

    Start-Process -FilePath (Join-Path $Target $ExeName) -WorkingDirectory $Target
    Remove-Item -LiteralPath $Zip -Force -ErrorAction SilentlyContinue
    Write-Log 'PSMgr update installed'
} catch {
    Write-Log ('ERROR ' + $_.Exception.Message)
} finally {
    if ($stage -and (Test-Path -LiteralPath $stage)) {
        Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
    }
}
)PS1";

} // namespace

UpdateManager::UpdateManager(QObject *parent)
    : QObject(parent), m_manager(new QNetworkAccessManager(this))
{
}

UpdateManager::~UpdateManager()
{
    if (m_reply) {
        m_reply->abort();
        m_reply->deleteLater();
    }
}

void UpdateManager::check(bool manual)
{
    if (m_state != State::Idle) {
        return;
    }
    m_manual = manual;
    m_state = State::Checking;
    QNetworkReply *reply = get(QUrl(AppVersion::updateManifestUrl()));
    if (!reply) {
        m_state = State::Idle;
        emit checkFinished(false, UpdateInfo(),
                           QStringLiteral("Network is unavailable"), manual);
    }
}

void UpdateManager::downloadAndInstall()
{
    if (m_state != State::Idle || !m_info.valid) {
        emit installPrepared(QStringLiteral("No verified update is available"));
        return;
    }

    const QUrl base(AppVersion::updateManifestUrl());
    const QUrl url = base.resolved(QUrl(m_info.url));
    if (!url.isValid() || url.scheme() != QStringLiteral("https")) {
        emit installPrepared(QStringLiteral("Unsafe update URL in manifest"));
        return;
    }

    m_state = State::Downloading;
    m_zipPath = QDir::temp().filePath(
        QStringLiteral("psmgr-update-%1.zip")
            .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    QFile::remove(m_zipPath);

    QNetworkReply *reply = get(url);
    if (!reply) {
        m_state = State::Idle;
        emit installPrepared(QStringLiteral("Network is unavailable"));
        return;
    }
    connect(reply, &QNetworkReply::downloadProgress,
            this, &UpdateManager::onDownloadProgress);
}

QNetworkReply *UpdateManager::get(const QUrl &url)
{
    if (m_reply) {
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }

    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(15000);
    m_reply = m_manager->get(request);

    if (m_state == State::Checking) {
        connect(m_reply, &QNetworkReply::finished,
                this, &UpdateManager::onManifestFinished);
    } else if (m_state == State::Downloading) {
        connect(m_reply, &QNetworkReply::finished,
                this, &UpdateManager::onDownloadFinished);
    }
    return m_reply;
}

void UpdateManager::onManifestFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply || reply != m_reply) {
        return;
    }

    const QByteArray body = reply->readAll();
    const QString error = replyError(reply, body);
    reply->deleteLater();
    m_reply = nullptr;
    m_state = State::Idle;

    if (!error.isEmpty()) {
        emit checkFinished(false, UpdateInfo(), error, m_manual);
        return;
    }

    UpdateInfo info;
    QString parseError;
    if (!parseManifest(body, &info, &parseError)) {
        emit checkFinished(false, UpdateInfo(), parseError, m_manual);
        return;
    }

    const QString current = AppVersion::current();
    bool available = compareVersions(info.version, current) > 0;
    if (!info.minimumVersion.isEmpty()
        && compareVersions(current, info.minimumVersion) < 0) {
        available = true;
    }

    m_info = info;
    emit checkFinished(available, info, QString(), m_manual);
}

void UpdateManager::onDownloadProgress(qint64 received, qint64 total)
{
    emit progress(received, total);
}

void UpdateManager::onDownloadFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply || reply != m_reply) {
        return;
    }

    const QByteArray data = reply->readAll();
    const QString error = replyError(reply, data);
    reply->deleteLater();
    m_reply = nullptr;
    m_state = State::Idle;

    if (!error.isEmpty()) {
        emit installPrepared(error);
        return;
    }
    if (data.isEmpty()) {
        emit installPrepared(QStringLiteral("Downloaded update is empty"));
        return;
    }

    QFile file(m_zipPath);
    if (!file.open(QIODevice::WriteOnly)
        || file.write(data) != data.size()) {
        file.close();
        QFile::remove(m_zipPath);
        emit installPrepared(file.errorString());
        return;
    }
    file.close();

    if (!verifyDownload(m_zipPath, m_info.sha256)) {
        QFile::remove(m_zipPath);
        emit installPrepared(QStringLiteral("Update checksum mismatch"));
        return;
    }

    const QString scriptPath = QDir::temp().filePath(
        QStringLiteral("psmgr-update-%1.ps1")
            .arg(QUuid::createUuid().toString(QUuid::WithoutBraces)));
    if (!writeInstaller(scriptPath)) {
        QFile::remove(m_zipPath);
        emit installPrepared(QStringLiteral("Could not create updater script"));
        return;
    }
    if (!startInstaller(m_zipPath, scriptPath)) {
        QFile::remove(m_zipPath);
        emit installPrepared(QStringLiteral("Could not start updater"));
        return;
    }

    emit installPrepared(QString());
}

bool UpdateManager::parseManifest(const QByteArray &body, UpdateInfo *info,
                                  QString *error) const
{
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(body, &parse);
    if (parse.error != QJsonParseError::NoError || !document.isObject()) {
        *error = QStringLiteral("Invalid update manifest: %1")
                     .arg(parse.errorString());
        return false;
    }

    const QJsonObject root = document.object();
    info->version = root.value(QStringLiteral("version")).toString().trimmed();
    info->channel = root.value(QStringLiteral("channel")).toString();
    info->publishedAt =
        root.value(QStringLiteral("publishedAt")).toString();
    info->minimumVersion =
        root.value(QStringLiteral("minimumVersion")).toString().trimmed();

    const QJsonValue notes = root.value(QStringLiteral("notes"));
    if (notes.isArray()) {
        for (const QJsonValue &note : notes.toArray()) {
            const QString text = note.toString().trimmed();
            if (!text.isEmpty()) {
                info->notes.append(text);
            }
        }
    }

    const QJsonObject files = root.value(QStringLiteral("files")).toObject();
    const QJsonObject windows = files.value(QStringLiteral("windows")).toObject();
    info->url = windows.value(QStringLiteral("url")).toString().trimmed();
    info->filename =
        windows.value(QStringLiteral("filename")).toString().trimmed();
    info->sha256 =
        windows.value(QStringLiteral("sha256")).toString().trimmed();
    info->size = static_cast<qint64>(
        windows.value(QStringLiteral("size")).toVariant().toLongLong());

    if (info->version.isEmpty() || info->url.isEmpty()
        || info->sha256.length() != 64) {
        *error = QStringLiteral("Update manifest is incomplete");
        return false;
    }
    for (QChar ch : info->sha256) {
        if (!isHexDigit(ch)) {
            *error = QStringLiteral("Update manifest has an invalid checksum");
            return false;
        }
    }

    info->valid = true;
    return true;
}

bool UpdateManager::verifyDownload(const QString &path,
                                   const QString &expectedHash) const
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    while (!file.atEnd()) {
        const QByteArray chunk = file.read(1024 * 1024);
        if (chunk.isEmpty()) {
            return false;
        }
        hash.addData(chunk);
    }
    return QString::fromLatin1(hash.result().toHex())
               .compare(expectedHash, Qt::CaseInsensitive)
           == 0;
}

bool UpdateManager::writeInstaller(const QString &path) const
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    const QByteArray script = QByteArray::fromRawData(
        kInstallerScript, static_cast<int>(qstrlen(kInstallerScript)));
    return file.write(script) == script.size();
}

bool UpdateManager::startInstaller(const QString &zipPath,
                                   const QString &scriptPath)
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList arguments = {
        QStringLiteral("-NoProfile"),
        QStringLiteral("-ExecutionPolicy"),
        QStringLiteral("Bypass"),
        QStringLiteral("-WindowStyle"),
        QStringLiteral("Hidden"),
        QStringLiteral("-File"),
        scriptPath,
        QStringLiteral("-Zip"),
        zipPath,
        QStringLiteral("-Target"),
        appDir,
        QStringLiteral("-ProcessId"),
        QString::number(QCoreApplication::applicationPid()),
        QStringLiteral("-ExeName"),
        QStringLiteral("PassVault.exe")
    };
    return QProcess::startDetached(QStringLiteral("powershell.exe"), arguments,
                                   appDir);
}

int UpdateManager::compareVersions(const QString &left, const QString &right)
{
    QString a = left.trimmed();
    QString b = right.trimmed();
    if (a.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        a.remove(0, 1);
    }
    if (b.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        b.remove(0, 1);
    }

    const QStringList ap = a.split(QLatin1Char('.'));
    const QStringList bp = b.split(QLatin1Char('.'));
    const int count = qMax(ap.size(), bp.size());
    for (int i = 0; i < count; ++i) {
        const int av = leadingInt(ap.value(i));
        const int bv = leadingInt(bp.value(i));
        if (av != bv) {
            return av < bv ? -1 : 1;
        }
    }
    return 0;
}
