#pragma once

#include <QObject>
#include <QVariantList>

// What Claude Code may do, or never do, without asking: the rules "Always"
// writes, read from ~/.claude/settings.json and from the folders you work in.
// Lumo only ever takes one away, after a click, with a dated backup of the file.
class Rules : public QObject {
    Q_OBJECT
    // [{rule, kind: allow | ask | deny, file, where}]
    Q_PROPERTY(QVariantList all READ all NOTIFY changed)
public:
    explicit Rules(QObject *parent = nullptr) : QObject(parent) {}
    QVariantList all() const { return m_all; }

    Q_INVOKABLE void read(const QStringList &folders);
    Q_INVOKABLE bool remove(const QString &file, const QString &kind, const QString &rule);
    static QVariantList fromFile(const QString &file, const QString &where);

signals:
    void changed();
    void notice(const QString &text, bool ok);

private:
    QVariantList m_all;
    QStringList m_folders;
};
