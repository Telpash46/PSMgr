#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

struct UpdateInfo
{
    QString version;
    QString channel;
    QString publishedAt;
    QStringList notes;
    QString minimumVersion;
    QString url;
    QString filename;
    QString sha256;
    qint64 size = 0;
    bool valid = false;
};

class UpdateManager : public QObject
{
    Q_OBJECT

public:
    explicit UpdateManager(QObject *parent = nullptr);
    ~UpdateManager() override;

    // `manual` makes up-to-date and error states visible to the user.
    void check(bool manual = false);
    void downloadAndInstall();

signals:
    void checkFinished(bool available, const UpdateInfo &info,
                       const QString &error, bool manual);
    void progress(qint64 received, qint64 total);
    void installPrepared(const QString &error);

private slots:
    void onManifestFinished();
    void onDownloadFinished();
    void onDownloadProgress(qint64 received, qint64 total);

private:
    enum class State { Idle, Checking, Downloading };

    QNetworkReply *get(const QUrl &url);
    bool parseManifest(const QByteArray &body, UpdateInfo *info,
                       QString *error) const;
    bool verifyDownload(const QString &path, const QString &expectedHash) const;
    bool writeInstaller(const QString &path) const;
    bool startInstaller(const QString &zipPath, const QString &scriptPath);
    static int compareVersions(const QString &left, const QString &right);

    QNetworkAccessManager *m_manager = nullptr;
    QNetworkReply *m_reply = nullptr;
    State m_state = State::Idle;
    UpdateInfo m_info;
    bool m_manual = false;
    QString m_zipPath;
};
