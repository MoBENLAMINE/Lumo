#include "Options.h"
#include "Wardrobe.h"

#include <QJSValue>
#include <QSettings>

namespace {
struct Default { const char *key; QVariant value; };
const QList<Default> &defaults() {
    static const QList<Default> all = {
        // agents
        {"answerSeconds", 105},          // how long a request stays in the island
        {"listenMinutes", 0},            // how long a finished session listens for a message
        {"holdRisky", true},             // hold the button to allow something risky
        {"quotaAlerts", true},           // at 80 and 95 % of a plan limit, and when it's back
        {"pullRequests", true},          // follow the pull request of each session (needs gh)
        {"doneNotices", true},           // say so when a session finishes
        {"folders", QStringList()},      // where sessions ran, newest first
        {"projectLooks", QVariantMap()}, // folder → {color, outfit, sound}
        {"rulesets", QVariantList()},    // automations: [{when, project, then, text, on}]
        // away and quiet
        {"focusMode", false},            // a focus session holds everything but requests back
        // chat and dictation
        {"translateTo", QStringLiteral("English")},
        {"livePreview", true},           // the words while you still speak
        // pages
        {"pages", QStringList{QStringLiteral("agents"), QStringLiteral("chat"), QStringLiteral("media"), QStringLiteral("today"),
                              QStringLiteral("controls"), QStringLiteral("system"), QStringLiteral("tools")}},
        {"hiddenPages", QStringList()},
        {"remindMinutes", 10},           // before an event (0: no reminder)
        {"clipboardHistory", false},
        {"countdowns", QVariantList()},  // named timers: [{id, name, end, total}]
        // the companion on the desktop
        {"roam", false},
        {"roamX", 0.9},
        // reading
        {"textScale", 1.0},
        {"highContrast", false},
        // the app itself
        {"checkUpdates", true},
        {"welcomed", false},
    };
    return all;
}
// The clothes of each project's look, by the names they have today.
QVariantMap currentLooks(QVariantMap looks) {
    for (QVariant &project : looks) {
        QVariantMap look = project.toMap();
        for (const QString &half : {QStringLiteral("head"), QStringLiteral("outfit")})
            if (look.contains(half)) look[half] = wardrobeId(look.value(half).toString());
        project = look;
    }
    return looks;
}
QString path(const QString &key) { return QStringLiteral("options/") + key; }
}

// The two-argument constructor is the one for subclasses: with the other, Qt
// mixes up our own signals with those of the properties.
Options::Options(QObject *parent) : QQmlPropertyMap(this, parent) {
    reload();
    connect(this, &QQmlPropertyMap::valueChanged, this, &Options::save);
}

void Options::reload() {
    const QSettings s;
    for (const Default &d : defaults()) {
        const QString key = QLatin1String(d.key);
        QVariant v = s.value(path(key), d.value);
        // An .ini file gives text back: make it the type QML expects again.
        if (v.metaType() != d.value.metaType() && !v.convert(d.value.metaType())) v = d.value;
        if (key == QLatin1String("projectLooks")) v = currentLooks(v.toMap());
        insert(key, v);
        emit changed(key);
    }
}

QVariant Options::updateValue(const QString &key, const QVariant &input) {
    QVariant v = input;
    if (v.metaType() == QMetaType::fromType<QJSValue>()) v = v.value<QJSValue>().toVariant();
    for (const Default &d : defaults())
        if (key == QLatin1String(d.key) && v.metaType() != d.value.metaType()) v.convert(d.value.metaType());
    return v;
}

void Options::set(const QString &key, const QVariant &value) {
    if (this->value(key) == value) return;
    insert(key, value);
    save(key, value);
}

void Options::save(const QString &key, const QVariant &value) {
    QSettings().setValue(path(key), value);
    emit changed(key);
}
