#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QUrl>

// How Lumo behaves, beyond the basics in Shell and the theme in Looks: the
// colors your desktop lends to a theme, reduce
// motion, hiding in fullscreen, what the resting pill shows; plus exporting
// and importing all settings, and a problem report for the clipboard.
class Prefs : public QObject {
    Q_OBJECT
    // The desktop's own accent (Windows' or KDE's), and the wallpaper's: read
    // when a theme asks for one, and again when they change.
    Q_PROPERTY(QColor desktopAccent READ desktopAccent NOTIFY accentChanged)
    Q_PROPERTY(QColor wallpaperAccent READ wallpaperAccent NOTIFY accentChanged)
    // the light behind the player that swells with the music
    Q_PROPERTY(bool visualizer READ visualizer WRITE setVisualizer NOTIFY changed)
    // the card takes the album art's colors
    Q_PROPERTY(bool albumColors READ albumColors WRITE setAlbumColors NOTIFY changed)
    Q_PROPERTY(bool reduceMotion READ reduceMotion WRITE setReduceMotion NOTIFY changed)
    Q_PROPERTY(bool hideOnFullscreen READ hideOnFullscreen WRITE setHideOnFullscreen NOTIFY changed)
    // The resting pill: a clock, and up to two small items
    // (weather | battery | cpu | memory | network | date | timer)
    Q_PROPERTY(bool pillClock READ pillClock WRITE setPillClock NOTIFY changed)
    Q_PROPERTY(QStringList pillItems READ pillItems WRITE setPillItems NOTIFY changed)
    // The long pill: a wider resting pill with more items, in your order.
    Q_PROPERTY(bool longPill READ longPill WRITE setLongPill NOTIFY changed)
    Q_PROPERTY(QStringList longPillItems READ longPillItems WRITE setLongPillItems NOTIFY changed)
    // The dashboard: a whole screen of tiles, in your order, on the screen you pick
    Q_PROPERTY(QStringList dashboardTiles READ dashboardTiles WRITE setDashboardTiles NOTIFY changed)
    Q_PROPERTY(QString dashboardScreen READ dashboardScreen WRITE setDashboardScreen NOTIFY changed)
public:
    explicit Prefs(QObject *parent = nullptr);

    QColor desktopAccent() const;
    QColor wallpaperAccent() const;
    QString wallpaperPath() const;
    bool visualizer() const;
    void setVisualizer(bool on);
    bool albumColors() const;
    void setAlbumColors(bool on);
    bool reduceMotion() const;
    void setReduceMotion(bool on);
    bool hideOnFullscreen() const;
    void setHideOnFullscreen(bool on);
    bool pillClock() const;
    void setPillClock(bool on);
    QStringList pillItems() const;
    void setPillItems(const QStringList &items);
    bool longPill() const;
    void setLongPill(bool on);
    QStringList longPillItems() const;
    void setLongPillItems(const QStringList &items);
    QStringList dashboardTiles() const;
    void setDashboardTiles(const QStringList &tiles);
    QString dashboardScreen() const;
    void setDashboardScreen(const QString &name);

    // Every setting, into one .ini file (Settings → General → Backup).
    Q_INVOKABLE bool exportSettings(const QUrl &file) const;
    Q_INVOKABLE bool importSettings(const QUrl &file);
    // Lumo's version, the system and the main settings, with your user name,
    // computer name and home folder taken out; copied to the clipboard.
    Q_INVOKABLE QString problemReport() const;
    Q_INVOKABLE void copyProblemReport() const;

    // The most vivid color of an image, softened to read well as an accent
    // (also used for album covers).
    static QColor vividColor(const QImage &image);

signals:
    void accentChanged();
    void changed();
    void imported();

private:
    void updateAccent();
    static QColor readDesktopAccent();

    mutable QColor m_desktop, m_wallpaper;   // invalid until asked for
    QFileSystemWatcher m_watcher;
};
