#include "Selection.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>
#include <QTimer>

#include "Keycodes.h"
#include "Platform.h"

void Selection::grab(const std::function<void(const QString &)> &then) {
#ifdef Q_OS_WIN
    QClipboard *clipboard = QGuiApplication::clipboard();
    const QMimeData *had = clipboard->mimeData();
    const bool hadText = had && had->hasText() && !had->hasImage();
    const QString saved = hadText ? had->text() : QString();
    if (hadText) clipboard->clear();   // so that "nothing selected" isn't what was there before
    Platform::releaseModifiers();
    QTimer::singleShot(40, this, [] { Platform::pressChord({KEY_LEFTCTRL, KEY_C}); });
    QTimer::singleShot(260, this, [then, saved, hadText] {
        const QString text = QGuiApplication::clipboard()->text();
        if (hadText) QGuiApplication::clipboard()->setText(saved);
        then(text);
    });
#else
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [p, then](int code) {
        const QString text = code == 0 ? QString::fromUtf8(p->readAllStandardOutput()) : QString();
        p->deleteLater();
        then(text);
    });
    connect(p, &QProcess::errorOccurred, this, [p, then](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart) return;
        p->deleteLater();
        then(QString());
    });
    p->start(QStringLiteral("wl-paste"), {QStringLiteral("--primary"), QStringLiteral("--no-newline"), QStringLiteral("--type"), QStringLiteral("text")});
#endif
}
