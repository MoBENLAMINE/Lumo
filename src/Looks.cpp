#include "Looks.h"
#include "Prefs.h"

#include <QClipboard>
#include <QDirIterator>
#include <QFile>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPalette>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSaveFile>
#include <QSettings>
#include <QStyleHints>

#include <algorithm>

namespace {
// What an older Lumo's look was made of (look/reduceMotion is still in use).
const QStringList kOld = {QStringLiteral("look/theme"), QStringLiteral("look/customBackground"), QStringLiteral("look/opacity"),
                          QStringLiteral("look/accent"), QStringLiteral("look/customAccent")};
const QString kMode = QStringLiteral("theme/mode"), kCurrent = QStringLiteral("theme/current"), kMine = QStringLiteral("theme/mine");
constexpr qint64 kMost = 64 * 1024;
}

Looks::Looks(const Prefs *prefs, QObject *parent) : QObject(parent), m_prefs(prefs), m_systemFont(QGuiApplication::font().family()), m_family(m_systemFont) {
    QDirIterator fonts(QStringLiteral(":/lumo/fonts"), {QStringLiteral("*.ttf")});
    while (fonts.hasNext()) QFontDatabase::addApplicationFont(fonts.next());

    adopt();
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &Looks::updateDark);
    m_mode = savedMode();
    updateDark();
}

QString Looks::savedMode() {
    const QString mode = QSettings().value(kMode).toString();
    return mode == QLatin1String("light") || mode == QLatin1String("dark") ? mode : QStringLiteral("system");
}

// What an older Lumo looked like, the first time or in a backup you import. Its
// settings are then removed: finding them again means an import brought them.
void Looks::adopt() {
    QSettings s;
    if (std::none_of(kOld.begin(), kOld.end(), [&s](const QString &key) { return s.contains(key); })) return;
    QString mode;
    const QString look = migrated(&mode);
    s.setValue(kMode, mode);
    s.setValue(kCurrent, look);
    for (const QString &key : kOld) s.remove(key);
}

QString Looks::migrated(QString *mode) {
    const QSettings s;
    const QString theme = s.value(QStringLiteral("look/theme")).toString();
    // glass and the night sky had no light version
    const bool night = theme == QLatin1String("glass") || theme == QLatin1String("starfall");
    *mode = theme == QLatin1String("light") ? theme : night || theme == QLatin1String("dark") ? QStringLiteral("dark") : QStringLiteral("system");
    QJsonObject shared, dark, light;
    QString base = QStringLiteral("classic");
    if (theme == QLatin1String("glass") || theme == QLatin1String("starfall")) base = theme;
    if (theme == QLatin1String("custom")) {
        const QColor bg(s.value(QStringLiteral("look/customBackground"), QStringLiteral("#101820")).toString());
        const bool bright = bg.lightnessF() > 0.6;
        *mode = bright ? QStringLiteral("light") : QStringLiteral("dark");
        QJsonObject &own = bright ? light : dark;
        own[QStringLiteral("bg")] = bg.name();
        own[QStringLiteral("bg2")] = bg.darker(115).name();
        if (!bright) own[QStringLiteral("card")] = bg.lighter(135).name();
        if (!bright) own[QStringLiteral("control")] = bg.lighter(170).name();
    }
    const double opacity = s.value(QStringLiteral("look/opacity"), 1.0).toDouble();
    if (opacity < (base == QLatin1String("glass") ? 0.6 : 1.0)) shared[QStringLiteral("opacity")] = opacity;
    const QString accent = s.value(QStringLiteral("look/accent"), QStringLiteral("claude")).toString();
    if (accent != QLatin1String("claude")) shared[QStringLiteral("accentSource")] = accent;
    if (accent == QLatin1String("custom")) shared[QStringLiteral("customAccent")] = s.value(QStringLiteral("look/customAccent")).toString();
    if (base == QLatin1String("classic") && shared.isEmpty() && dark.isEmpty() && light.isEmpty()) return {};
    return QString::fromUtf8(QJsonDocument(QJsonObject{{QStringLiteral("base"), base}, {QStringLiteral("shared"), shared},
        {QStringLiteral("dark"), dark}, {QStringLiteral("light"), light}}).toJson(QJsonDocument::Compact));
}

void Looks::setMode(const QString &mode) {
    if (mode == m_mode || !(mode == QLatin1String("system") || mode == QLatin1String("light") || mode == QLatin1String("dark"))) return;
    m_mode = mode;
    QSettings().setValue(kMode, mode);
    updateDark();
    emit changed();
}

void Looks::updateDark() {
    QStyleHints *hints = QGuiApplication::styleHints();
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    // The windows' title bars too. Unset, the hint is the system's own again.
    const Qt::ColorScheme wanted = m_mode == QLatin1String("light") ? Qt::ColorScheme::Light : m_mode == QLatin1String("dark") ? Qt::ColorScheme::Dark : Qt::ColorScheme::Unknown;
    hints->setColorScheme(wanted);
#endif
    bool dark = m_mode == QLatin1String("dark");
    // A desktop that doesn't say keeps Lumo dark, as it always was.
    if (m_mode == QLatin1String("system")) dark = hints->colorScheme() != Qt::ColorScheme::Light;
    if (dark == m_dark) return;
    m_dark = dark;
    emit darkChanged();
}

QString Looks::current() const { return QSettings().value(kCurrent).toString(); }
void Looks::setCurrent(const QString &json) { QSettings().setValue(kCurrent, json); emit changed(); }
QString Looks::mine() const { return QSettings().value(kMine).toString(); }
void Looks::setMine(const QString &json) { QSettings().setValue(kMine, json); emit changed(); }

QStringList Looks::families() const {
    QStringList all;
    for (const QString &f : QFontDatabase::families())
        if (!f.startsWith(QLatin1Char('@')) && !QFontDatabase::isPrivateFamily(f)) all << f;
    return all;
}

void Looks::reload() {
    adopt();
    m_mode = savedMode();
    updateDark();
    emit changed();
}

// ------------------------------------------------------------ font

void Looks::useFont(const QString &family) {
    const QString to = family.isEmpty() ? m_systemFont : family, from = m_family;
    if (to == from) return;
    m_family = to;
    // What is made from now on, then what is already there: a QML text only
    // reads the application's font when it is created.
    QFont font = QGuiApplication::font();
    font.setFamily(to);
    QGuiApplication::setFont(font);
    for (QWindow *w : QGuiApplication::allWindows())
        if (auto *window = qobject_cast<QQuickWindow *>(w)) setFont(window->contentItem(), from, to);
}

void Looks::setFont(QQuickItem *item, const QString &from, const QString &to) {
    if (item->property("fontIsland").toBool()) return;   // the preview wears its own
    const QVariant v = item->property("font");
    if (v.metaType() == QMetaType::fromType<QFont>()) {
        QFont font = v.value<QFont>();
        if (font.family() == from) {   // one with a font of its own keeps it
            font.setFamily(to);
            item->setProperty("font", font);
        }
    }
    for (QQuickItem *child : item->childItems()) setFont(child, from, to);
}

// ------------------------------------------------------------ files and pictures

bool Looks::save(const QUrl &file, const QString &text) const {
    QSaveFile f(file.toLocalFile());
    return f.open(QIODevice::WriteOnly) && f.write(text.toUtf8()) >= 0 && f.commit();
}

QString Looks::open(const QUrl &file) const {
    QFile f(file.toLocalFile());
    if (!f.open(QIODevice::ReadOnly) || f.size() > kMost) return {};
    return QString::fromUtf8(f.readAll());
}

void Looks::copy(const QString &text) const { QGuiApplication::clipboard()->setText(text); }
QString Looks::pasted() const { return QGuiApplication::clipboard()->text().left(kMost); }

QColor Looks::colorOf(const QUrl &picture) const {
    if (picture.isEmpty()) return m_prefs->wallpaperAccent();
    QImageReader reader(picture.toLocalFile());
    reader.setDecideFormatFromContent(true);
    reader.setScaledSize(QSize(48, 48));
    return Prefs::vividColor(reader.read());
}

QUrl Looks::wallpaper() const {
    const QString path = m_prefs->wallpaperPath();
    return path.isEmpty() ? QUrl() : QUrl::fromLocalFile(path);
}
