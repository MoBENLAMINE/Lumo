#include "Rules.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace {
const QString kPermissions = QStringLiteral("permissions");

QJsonObject load(const QString &file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
}
}

QVariantList Rules::fromFile(const QString &file, const QString &where) {
    QVariantList out;
    const QJsonObject permissions = load(file).value(kPermissions).toObject();
    for (const char *kind : {"allow", "ask", "deny"})
        for (const auto &rule : permissions.value(QLatin1String(kind)).toArray())
            out << QVariantMap{{QStringLiteral("rule"), rule.toString()}, {QStringLiteral("kind"), QLatin1String(kind)},
                               {QStringLiteral("file"), file}, {QStringLiteral("where"), where}};
    return out;
}

void Rules::read(const QStringList &folders) {
    m_folders = folders;
    m_all = fromFile(QDir::homePath() + QStringLiteral("/.claude/settings.json"), tr("Everywhere"));
    for (const QString &folder : folders)
        for (const char *name : {"/.claude/settings.local.json", "/.claude/settings.json"})
            if (folder != QDir::homePath()) m_all += fromFile(folder + QLatin1String(name), QDir(folder).dirName());
    emit changed();
}

bool Rules::remove(const QString &file, const QString &kind, const QString &rule) {
    QJsonObject settings = load(file);
    QJsonObject permissions = settings.value(kPermissions).toObject();
    QJsonArray kept;
    bool found = false;
    for (const auto &r : permissions.value(kind).toArray()) {
        if (!found && r.toString() == rule) found = true;
        else kept.append(r);
    }
    if (!found) {
        read(m_folders);   // it changed under us: show what it says now
        return false;
    }
    if (!QFile::copy(file, file + QStringLiteral(".lumo-backup-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz")))) {
        emit notice(tr("Couldn't make a backup, so nothing was changed."), false);
        return false;
    }
    permissions.insert(kind, kept);
    settings.insert(kPermissions, permissions);
    QSaveFile f(file);
    const bool ok = f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(settings).toJson(QJsonDocument::Indented)) > 0 && f.commit();
    emit notice(ok ? tr("Rule removed: Claude will ask again") : tr("Couldn't write %1.").arg(file), ok);
    read(m_folders);
    return ok;
}
