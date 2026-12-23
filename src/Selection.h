#pragma once

#include <QObject>
#include <functional>

// The text selected in the app in front.
class Selection : public QObject {
    Q_OBJECT
public:
    explicit Selection(QObject *parent = nullptr) : QObject(parent) {}
    // On Linux the selection is there to read; on Windows the app is asked to copy
    // it, and the clipboard gets back what it held.
    void grab(const std::function<void(const QString &text)> &then);

signals:
    // The shortcut to ask Claude about the selection: here it is ("" for none).
    void asked(const QString &text);
};
