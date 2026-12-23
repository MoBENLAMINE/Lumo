#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QUrl>

class Options;

// New versions of Lumo, from its GitHub releases: looked for once a day (or when
// you ask), shown with what's new. On Windows a click downloads the installer,
// checks it against the SHA-256 GitHub gives, and runs it; elsewhere the click
// opens the release. Nothing is ever downloaded or installed by itself.
class Updates : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString version READ version NOTIFY changed)   // the newer one, or ""
    Q_PROPERTY(QString notes READ notes NOTIFY changed)
    Q_PROPERTY(QUrl page READ page NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(double progress READ progress NOTIFY changed)  // 0 to 1 while downloading, else -1
public:
    explicit Updates(Options *options, QObject *parent = nullptr);
    QString version() const { return m_version; }
    QString notes() const { return m_notes; }
    QUrl page() const { return m_page; }
    QString status() const { return m_status; }
    double progress() const { return m_progress; }

    Q_INVOKABLE void check();
    Q_INVOKABLE void install();

    // Is version `a` ("1.10.0", "v1.2") newer than `b`?
    static bool newer(const QString &a, const QString &b);

signals:
    void changed();
    void quitForUpdate();

private:
    void say(const QString &status);
    Options *m_options;
    QNetworkAccessManager m_net;
    QTimer m_daily;
    QString m_version, m_notes, m_status, m_sha256;
    QUrl m_page, m_installer;
    double m_progress = -1;
};
