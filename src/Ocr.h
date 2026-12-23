#pragma once

#include <QImage>
#include <QObject>
#include <QTimer>
#include <QUrl>

// Reads the text in a picture, on this computer: with Windows' own recognizer,
// or tesseract on Linux. The picture is a region you select, or a file.
class Ocr : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit Ocr(QObject *parent = nullptr);
    bool available() const;
    bool busy() const { return m_busy; }
    Q_INVOKABLE void capture();
    Q_INVOKABLE void readFile(const QUrl &file);

signals:
    void busyChanged();
    // The text, already on the clipboard; or why there is none.
    void done(const QString &text, const QString &error);

private:
    void read(const QImage &image);
    void finish(const QString &text, const QString &error = {});
    bool m_busy = false;
    QTimer m_waiting;   // Windows: for the Snipping Tool's picture
};
