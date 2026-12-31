#pragma once

#include <QHash>
#include <QString>

// Five costumes were replaced by original ones. A choice made before that, in the
// settings, in a backup or on a phone not updated yet, moves to the new costume.
inline QString wardrobeId(const QString &id) {
    static const QHash<QString, QString> renamed = {
        {QStringLiteral("naruto"), QStringLiteral("ninja")},
        {QStringLiteral("luffy"), QStringLiteral("pirate")},
        {QStringLiteral("zoro"), QStringLiteral("duelist")},
        {QStringLiteral("zorowano"), QStringLiteral("samurai")},
        {QStringLiteral("goku"), QStringLiteral("boxer")},
    };
    return renamed.value(id, id);
}
