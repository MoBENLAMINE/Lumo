#pragma once

#include <QQmlPropertyMap>

// Settings that are only a value: QML reads and writes them by name
// (options.quotaAlerts), and they are saved as they change. Their names and
// defaults are all in Options.cpp; a setting that does something in C++ when it
// changes is listened to with changed().
class Options : public QQmlPropertyMap {
    Q_OBJECT
public:
    explicit Options(QObject *parent = nullptr);
    void set(const QString &key, const QVariant &value);
    // Reads everything again, after an import.
    void reload();

signals:
    void changed(const QString &key);

private:
    void save(const QString &key, const QVariant &value);
};
