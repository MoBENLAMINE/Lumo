#pragma once

#include <QColor>
#include <QObject>
#include <QStringList>
#include <QUrl>

class QQuickItem;
class Prefs;

// Your themes: the one Lumo wears, those you made, and whether they show their
// dark or their light version. What a theme is made of is QML's business
// (qml/Themes.js); here it is only text, kept, exported and imported.
class Looks : public QObject {
    Q_OBJECT
    // system | light | dark: which version every theme shows. "system" follows
    // Windows' (or the desktop's) own setting, as it changes.
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY changed)
    Q_PROPERTY(bool dark READ dark NOTIFY darkChanged)
    // The theme in use, as JSON: { base, name, shared, dark, light }
    Q_PROPERTY(QString current READ current WRITE setCurrent NOTIFY changed)
    // The themes you saved: a JSON list of the same
    Q_PROPERTY(QString mine READ mine WRITE setMine NOTIFY changed)
    // The desktop's own font, and every font installed (or that Lumo brings).
    Q_PROPERTY(QString systemFont READ systemFont CONSTANT)
    Q_PROPERTY(QStringList families READ families CONSTANT)
public:
    explicit Looks(const Prefs *prefs, QObject *parent = nullptr);

    QString mode() const { return m_mode; }
    void setMode(const QString &mode);
    bool dark() const { return m_dark; }
    QString current() const;
    void setCurrent(const QString &json);
    QString mine() const;
    void setMine(const QString &json);
    QString systemFont() const { return m_systemFont; }
    QStringList families() const;

    // The font of every text that doesn't ask for one of its own; empty for the desktop's.
    Q_INVOKABLE void useFont(const QString &family);

    Q_INVOKABLE bool save(const QUrl &file, const QString &text) const;
    // At most 64 KB of text; empty when it can't be read.
    Q_INVOKABLE QString open(const QUrl &file) const;
    Q_INVOKABLE void copy(const QString &text) const;
    Q_INVOKABLE QString pasted() const;

    // The most vivid color of a picture; of the wallpaper without one.
    Q_INVOKABLE QColor colorOf(const QUrl &picture = {}) const;
    Q_INVOKABLE QUrl wallpaper() const;

    // Reads everything again, after an import.
    void reload();

    // The look an older Lumo's settings (look/theme…) amount to; empty when there are none.
    static QString migrated(QString *mode);

    // Every text under an item that wears `from` wears `to`.
    static void setFont(QQuickItem *item, const QString &from, const QString &to);

signals:
    void changed();
    void darkChanged();

private:
    static void adopt();
    static QString savedMode();
    void updateDark();

    const Prefs *m_prefs;
    QString m_mode, m_systemFont, m_family;
    bool m_dark = true;
};
