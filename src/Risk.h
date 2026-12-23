#pragma once

#include <QJsonObject>
#include <QRegularExpression>
#include <QString>

// Requests worth a second look: they can lose work, reach other people or
// change the whole machine. The phone uses the same patterns (Risk in
// android/…/Prefs.kt): keep the two in step.
namespace Risk {

// What the request could do: "delete", "admin", "publish", "history", "force",
// "download", "permissions", "disk", "database", "power", "external", or "".
inline QString kind(const QString &tool, const QJsonObject &input) {
    using R = QRegularExpression;
    struct Pattern { const char *kind; R re; };
    static const Pattern patterns[] = {
        {"delete", R(QStringLiteral("\\brm\\s+(-\\w*[rf]\\w*\\s+)+"))},
        {"delete", R(QStringLiteral("\\bRemove-Item\\b.*-Recurse"), R::CaseInsensitiveOption)},
        {"delete", R(QStringLiteral("\\b(rmdir|rd|del)\\s+/s\\b"), R::CaseInsensitiveOption)},
        {"admin", R(QStringLiteral("\\bsudo\\b"))},
        {"publish", R(QStringLiteral("\\bgit\\s+push\\b"))},
        {"publish", R(QStringLiteral("\\b(npm|pnpm|yarn|cargo|twine|gh)\\s+(publish|release)\\b"))},
        {"history", R(QStringLiteral("\\bgit\\s+reset\\s+--hard\\b"))},
        {"history", R(QStringLiteral("\\bgit\\s+clean\\b"))},
        {"download", R(QStringLiteral("\\b(curl|wget|irm|iwr)\\b[^|]*\\|\\s*(sh|bash|zsh|pwsh|iex)\\b"))},
        {"permissions", R(QStringLiteral("\\bchmod\\s+(-R\\s+)?777\\b"))},
        {"disk", R(QStringLiteral("\\b(dd\\s+\\w+=|mkfs\\w*|diskpart)|\\bformat\\s+[a-z]:|>\\s*/dev/sd"), R::CaseInsensitiveOption)},
        {"database", R(QStringLiteral("\\bdrop\\s+(table|database)\\b"), R::CaseInsensitiveOption)},
        {"power", R(QStringLiteral("\\b(shutdown|reboot)\\b"))},
        {"force", R(QStringLiteral("--force\\b|\\s-f\\s"))},
    };
    if (tool == QLatin1String("Bash") || tool == QLatin1String("PowerShell")) {
        const QString command = input.value(QStringLiteral("command")).toString();
        for (const Pattern &p : patterns)
            if (p.re.match(command).hasMatch()) return QLatin1String(p.kind);
        return {};
    }
    static const R acts(QStringLiteral("delete|remove|send|publish|merge"), R::CaseInsensitiveOption);
    return tool.startsWith(QLatin1String("mcp__")) && acts.match(tool.section(QStringLiteral("__"), 2)).hasMatch()
               ? QStringLiteral("external") : QString();
}

}
