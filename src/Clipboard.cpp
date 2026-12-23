#include "Clipboard.h"

#include <QClipboard>
#include <QDateTime>
#include <QGuiApplication>
#include <QMimeData>
#include <QProcess>

#include "Options.h"

namespace {
constexpr int kMaxItems = 30;
constexpr int kMaxText = 100'000;
const QString kKey = QStringLiteral("clipboardHistory");
}

Clipboard::Clipboard(Options *options, QObject *parent) : QObject(parent) {
    auto follow = [this, options] { watch(options->value(kKey).toBool()); };
    connect(options, &Options::changed, this, [follow](const QString &key) { if (key == kKey) follow(); });
#ifdef Q_OS_WIN
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, [this] {
        if (!m_on) return;
        const QMimeData *data = QGuiApplication::clipboard()->mimeData();
        if (!data || !data->hasText()) return;
        // What password managers put next to a secret, for clipboard histories to skip it.
        for (const QString &format : data->formats())
            if (format.contains(QLatin1String("ExcludeClipboardContentFromMonitorProcessing")) || format.contains(QLatin1String("CanIncludeInClipboardHistory"))
                || format.contains(QLatin1String("Clipboard Viewer Ignore"))) return;
        add(data->text());
    });
#endif
    follow();
}

Clipboard::~Clipboard() {
    m_on = false;
    if (m_watcher) {
        m_watcher->kill();
        m_watcher->waitForFinished(200);
    }
}

void Clipboard::watch(bool on) {
    if (on == m_on) return;
    m_on = on;
    if (!on) clear();
#ifndef Q_OS_WIN
    // On Wayland only the app in front sees the clipboard; wl-paste is told of every copy.
    if (!on) {
        if (m_watcher) m_watcher->kill();
        return;
    }
    m_watcher = new QProcess(this);
    m_buffer.clear();
    connect(m_watcher, &QProcess::readyReadStandardOutput, this, [this] {
        m_buffer += m_watcher->readAllStandardOutput();
        qsizetype end;
        while ((end = m_buffer.indexOf('\0')) >= 0) {
            add(QString::fromUtf8(m_buffer.left(end)));
            m_buffer.remove(0, end + 1);
        }
        if (m_buffer.size() > 8 * kMaxText) m_buffer.clear();
    });
    connect(m_watcher, &QProcess::finished, m_watcher, &QObject::deleteLater);
    m_watcher->start(QStringLiteral("wl-paste"),
                     {QStringLiteral("--type"), QStringLiteral("text"), QStringLiteral("--watch"), QStringLiteral("sh"), QStringLiteral("-c"),
                      QStringLiteral("if wl-paste --list-types | grep -q x-kde-passwordManagerHint; then cat >/dev/null; else cat; printf '\\0'; fi")});
#endif
}

void Clipboard::add(const QString &text) {
    if (!m_on || text.trimmed().isEmpty() || text.size() > kMaxText) return;
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items[i].toMap().value(QStringLiteral("text")).toString() == text) {
            m_items.removeAt(i);
            break;
        }
    m_items.prepend(QVariantMap{{QStringLiteral("text"), text}, {QStringLiteral("at"), QDateTime::currentMSecsSinceEpoch()}});
    while (m_items.size() > kMaxItems) m_items.removeLast();
    emit changed();
}

void Clipboard::copy(int index) {
    if (index < 0 || index >= m_items.size()) return;
    QGuiApplication::clipboard()->setText(m_items[index].toMap().value(QStringLiteral("text")).toString());
}

void Clipboard::remove(int index) {
    if (index < 0 || index >= m_items.size()) return;
    m_items.removeAt(index);
    emit changed();
}

void Clipboard::clear() {
    m_items.clear();
    emit changed();
}
