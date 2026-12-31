#include "Automations.h"

#include <QTimer>
#include <QVariantMap>

#include "AgentHub.h"
#include "Git.h"
#include "Options.h"

Automations::Automations(AgentHub *hub, Git *git, Options *options, QObject *parent) : QObject(parent), m_hub(hub), m_options(options) {
    connect(hub, &AgentHub::settled, this, [this](const QString &sessionId, const QString &how) {
        const int i = m_hub->sessions()->indexOf(sessionId);
        if (i >= 0) happened(how, sessionId, m_hub->sessions()->row(i).value(QStringLiteral("project")).toString());
    });
    // A message of your own opens the door again to a rule's; the rule's own doesn't.
    connect(hub, &AgentHub::prompted, this, [this](const QString &sessionId, const QString &text) {
        if (text != m_sent.value(sessionId)) m_sent.remove(sessionId);
    });
    connect(git, &Git::checksDone, this, [this](const QString &, bool passed, const QString &, const QString &folder) {
        for (const auto &row : m_hub->sessions()->rows())
            if (row.value(QStringLiteral("cwd")).toString() == folder) {
                happened(passed ? QStringLiteral("checksPassed") : QStringLiteral("checksFailed"), row.value(QStringLiteral("sessionId")).toString(),
                         row.value(QStringLiteral("project")).toString());
                break;
            }
    });
}

bool Automations::matches(const QVariantMap &rule, const QString &when, const QString &project) {
    const QString only = rule.value(QStringLiteral("project")).toString().trimmed();
    return rule.value(QStringLiteral("on"), true).toBool() && rule.value(QStringLiteral("when")).toString() == when
           && (only.isEmpty() || only.compare(project, Qt::CaseInsensitive) == 0);
}

void Automations::happened(const QString &when, const QString &sessionId, const QString &project) {
    for (const QVariant &v : m_options->value(QStringLiteral("rulesets")).toList()) {
        const QVariantMap rule = v.toMap();
        if (!matches(rule, when, project)) continue;
        const QString then = rule.value(QStringLiteral("then")).toString(), text = rule.value(QStringLiteral("text")).toString().trimmed();
        if (then == QLatin1String("sound")) {
            emit sound(text.isEmpty() ? QStringLiteral("finish") : text);
        } else if (then == QLatin1String("notice")) {
            emit notice(project, text);
        } else if (then == QLatin1String("message") && !text.isEmpty()) {
            // Once per prompt of yours: "when it finishes, run the tests" must not go round for ever.
            if (m_sent.contains(sessionId)) continue;
            m_sent.insert(sessionId, text);
            QTimer::singleShot(400, m_hub, [hub = m_hub, sessionId, text] { hub->tell(sessionId, text); });
        }
    }
}
