#include "Updates.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QVersionNumber>

#include "Options.h"
#include "Packaged.h"

namespace {
const QUrl kLatest(QStringLiteral("https://api.github.com/repos/MoBENLAMINE/Nilo/releases/latest"));
constexpr int kLookMs = 60 * 60 * 1000;         // every hour: is it a day yet?
constexpr qint64 kDay = 24 * 3600;
constexpr qint64 kMaxInstaller = 600LL * 1024 * 1024;

QNetworkRequest request(const QUrl &url) {
    QNetworkRequest r(url);
    r.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Nilo"));
    r.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    r.setTransferTimeout(30'000);
    return r;
}
}

Updates::Updates(Options *options, QObject *parent) : QObject(parent), m_options(options) {
    if (Packaged::isPackaged()) return;   // the Microsoft Store updates Nilo
    m_daily.setInterval(kLookMs);
    auto due = [this] {
        const qint64 last = QSettings().value(QStringLiteral("updates/checked")).toLongLong();
        if (m_options->value(QStringLiteral("checkUpdates")).toBool() && QDateTime::currentSecsSinceEpoch() - last > kDay) check();
    };
    connect(&m_daily, &QTimer::timeout, this, due);
    m_daily.start();
    QTimer::singleShot(20'000, this, due);   // not while the desktop is still starting
}

bool Updates::newer(const QString &a, const QString &b) {
    auto number = [](QString v) { return QVersionNumber::fromString(v.startsWith(u'v') ? v.mid(1) : v).normalized(); };
    return !number(a).isNull() && number(a) > number(b);
}

void Updates::say(const QString &status) {
    m_status = status;
    emit changed();
}

void Updates::check() {
    if (Packaged::isPackaged()) return say(tr("The Microsoft Store keeps Nilo up to date."));
    say(tr("Looking for a new version…"));
    QNetworkReply *reply = m_net.get(request(kLatest));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError && code != 404) {
            say(tr("Couldn't reach GitHub."));
            return;
        }
        QSettings().setValue(QStringLiteral("updates/checked"), QDateTime::currentSecsSinceEpoch());
        const QJsonObject o = QJsonDocument::fromJson(reply->readAll()).object();
        const QString tag = o.value(QStringLiteral("tag_name")).toString();
        if (code == 404 || !newer(tag, QCoreApplication::applicationVersion())) {
            m_version.clear();
            say(tr("Nilo is up to date."));
            return;
        }
        m_version = tag.startsWith(u'v') ? tag.mid(1) : tag;
        m_notes = o.value(QStringLiteral("body")).toString().left(8000);
        m_page = QUrl(o.value(QStringLiteral("html_url")).toString());
        m_installer.clear();
        for (const auto &v : o.value(QStringLiteral("assets")).toArray()) {
            const QJsonObject asset = v.toObject();
            const QString digest = asset.value(QStringLiteral("digest")).toString();
            if (!asset.value(QStringLiteral("name")).toString().endsWith(QLatin1String("-setup.exe")) || !digest.startsWith(QLatin1String("sha256:"))) continue;
            m_installer = QUrl(asset.value(QStringLiteral("browser_download_url")).toString());
            m_sha256 = digest.mid(7).toLower();
        }
        say({});
    });
}

void Updates::install() {
#ifdef Q_OS_WIN
    const bool canInstall = m_installer.isValid() && m_installer.scheme() == QLatin1String("https");
#else
    const bool canInstall = false;   // the package manager's job
#endif
    if (!canInstall) {
        if (m_page.scheme() == QLatin1String("https")) QDesktopServices::openUrl(m_page);
        return;
    }
    if (m_progress >= 0) return;
    m_progress = 0;
    say(tr("Downloading Nilo %1…").arg(m_version));
    QNetworkRequest r = request(m_installer);
    r.setTransferTimeout(120'000);
    QNetworkReply *reply = m_net.get(r);
    connect(reply, &QNetworkReply::downloadProgress, this, [this, reply](qint64 got, qint64 all) {
        if (got > kMaxInstaller) reply->abort();
        m_progress = all > 0 ? double(got) / double(all) : 0;
        emit changed();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_progress = -1;
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError) {
            say(tr("The download failed."));
            return;
        }
        if (QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex()) != m_sha256) {
            say(tr("The download isn't the file GitHub describes, so it was thrown away."));
            return;
        }
        QFile f(QStandardPaths::writableLocation(QStandardPaths::TempLocation) + QStringLiteral("/Nilo-%1-setup.exe").arg(m_version));
        if (!f.open(QIODevice::WriteOnly) || f.write(data) != data.size()) {
            say(tr("Couldn't save the installer."));
            return;
        }
        f.close();
        if (!QProcess::startDetached(f.fileName(), {QStringLiteral("/SILENT")})) {
            say(tr("Couldn't start the installer."));
            return;
        }
        emit quitForUpdate();
    });
}
