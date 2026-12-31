#pragma once

#include <QObject>
#include <QPointer>
#include <QVariantList>

class Options;
class QProcess;

// The texts you copied lately, for the Tools page. Off until you turn it on,
// in memory only, and never what a password manager marks as secret.
class Clipboard : public QObject {
    Q_OBJECT
    // [{text, at}], newest first
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
public:
    explicit Clipboard(Options *options, QObject *parent = nullptr);
    ~Clipboard() override;
    QVariantList items() const { return m_items; }
    Q_INVOKABLE void copy(int index);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE void clear();
    void add(const QString &text);

signals:
    void changed();

private:
    void watch(bool on);
    QVariantList m_items;
    bool m_on = false;
    QPointer<QProcess> m_watcher;
    QByteArray m_buffer;
};
