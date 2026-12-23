#include "Tools.h"

#include "Portal.h"

#include <QClipboard>
#include <QDBusArgument>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMimeData>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>

#include <cmath>

#ifdef Q_OS_WIN
#include <QCursor>
#include <QKeyEvent>
#include <QPainter>
#include <QPointer>
#include <QScreen>
#include <QWidget>
#include <functional>
#include <memory>
#endif

namespace {
constexpr int kShelfMax = 10;
const QString kShot = QStringLiteral("org.freedesktop.portal.Screenshot");
}

Tools::Tools(QObject *parent) : QObject(parent) {
    if (keepShelf()) {
        const QJsonArray saved = QJsonDocument::fromJson(QSettings().value(QStringLiteral("shelf/items")).toByteArray()).array();
        for (const auto &v : saved) {
            const QVariantMap item = v.toObject().toVariantMap();
            // a file that has gone since is dropped from the shelf
            if (item.value(QStringLiteral("kind")) == QLatin1String("file")
                && !QFileInfo::exists(QUrl(item.value(QStringLiteral("value")).toString()).toLocalFile())) continue;
            m_shelf.append(item);
        }
    }
}

bool Tools::keepShelf() const { return QSettings().value(QStringLiteral("shelf/keep"), false).toBool(); }

void Tools::setKeepShelf(bool on) {
    QSettings().setValue(QStringLiteral("shelf/keep"), on);
    save();
    emit shelfChanged();
}

void Tools::save() {
    QSettings s;
    if (!keepShelf()) { s.remove(QStringLiteral("shelf/items")); return; }
    s.setValue(QStringLiteral("shelf/items"), QJsonDocument(QJsonArray::fromVariantList(m_shelf)).toJson(QJsonDocument::Compact));
}

void Tools::add(const QVariantMap &item) {
    // the same thing dropped again moves to the front
    for (int i = 0; i < m_shelf.size(); ++i)
        if (m_shelf[i].toMap().value(QStringLiteral("value")) == item.value(QStringLiteral("value"))) { m_shelf.removeAt(i); break; }
    m_shelf.prepend(item);
    while (m_shelf.size() > kShelfMax) m_shelf.removeLast();
}

int Tools::addToShelf(const QVariantList &urls, const QString &text) {
    int added = 0;
    for (const QVariant &v : urls) {
        const QUrl url = v.toUrl().isValid() ? v.toUrl() : QUrl(v.toString());
        if (!url.isLocalFile()) continue;
        const QFileInfo info(url.toLocalFile());
        if (!info.exists()) continue;
        const bool image = !QImageReader::imageFormat(info.filePath()).isEmpty();
        add({{QStringLiteral("kind"), QStringLiteral("file")}, {QStringLiteral("value"), url.toString()},
             {QStringLiteral("name"), info.fileName()}, {QStringLiteral("isImage"), image},
             {QStringLiteral("isDir"), info.isDir()}});
        ++added;
    }
    if (!added && !text.trimmed().isEmpty()) {
        add({{QStringLiteral("kind"), QStringLiteral("text")}, {QStringLiteral("value"), text},
             {QStringLiteral("name"), text.simplified().left(80)}, {QStringLiteral("isImage"), false}});
        ++added;
    }
    if (added) { save(); emit shelfChanged(); }
    return added;
}

void Tools::removeFromShelf(int index) {
    if (index < 0 || index >= m_shelf.size()) return;
    m_shelf.removeAt(index);
    save();
    emit shelfChanged();
}

void Tools::clearShelf() {
    m_shelf.clear();
    save();
    emit shelfChanged();
}

void Tools::copyShelfItem(int index) {
    if (index < 0 || index >= m_shelf.size()) return;
    const QVariantMap item = m_shelf[index].toMap();
    auto *mime = new QMimeData;
    if (item.value(QStringLiteral("kind")) == QLatin1String("file")) {
        const QUrl url(item.value(QStringLiteral("value")).toString());
        mime->setUrls({url});
        // Dolphin and file managers paste a "copy" of what this names
        mime->setData(QStringLiteral("x-special/gnome-copied-files"), "copy\n" + url.toEncoded());
        mime->setText(url.toLocalFile());
        emit notice(tr("Copied the file"));
    } else {
        mime->setText(item.value(QStringLiteral("value")).toString());
        emit notice(tr("Copied the text"));
    }
    QGuiApplication::clipboard()->setMimeData(mime);
}

void Tools::openShelfItem(int index) {
    if (index < 0 || index >= m_shelf.size()) return;
    const QVariantMap item = m_shelf[index].toMap();
    if (item.value(QStringLiteral("kind")) == QLatin1String("file"))
        QDesktopServices::openUrl(QUrl(item.value(QStringLiteral("value")).toString()));
}

#ifdef Q_OS_WIN
namespace {
// A frozen copy of one screen, shown full screen with a loupe under the
// pointer: a click takes the pixel's color, Escape or a right click cancels.
class PickerOverlay : public QWidget {
public:
    using Done = std::function<void(const QColor &)>;
    PickerOverlay(QScreen *screen, Done done) : m_done(std::move(done)) {
        setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
        setAttribute(Qt::WA_DeleteOnClose);
        setMouseTracking(true);
        setCursor(Qt::CrossCursor);
        m_shot = screen->grabWindow(0);
        m_image = m_shot.toImage();
        setGeometry(screen->geometry());
    }

protected:
    QColor colorAt(QPoint p) const {
        const qreal dpr = m_shot.devicePixelRatio();
        const QPoint px(qBound(0, int(p.x() * dpr), m_image.width() - 1), qBound(0, int(p.y() * dpr), m_image.height() - 1));
        return m_image.pixelColor(px);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.drawPixmap(rect(), m_shot);
        if (!m_hover) return;
        const QPoint at = mapFromGlobal(QCursor::pos());
        const qreal dpr = m_shot.devicePixelRatio();
        constexpr int cells = 11, zoom = 10, size = cells * zoom;
        const QRect src(int(at.x() * dpr) - cells / 2, int(at.y() * dpr) - cells / 2, cells, cells);
        QRect loupe(at + QPoint(24, 24), QSize(size, size));
        if (loupe.right() > width()) loupe.moveRight(at.x() - 24);
        if (loupe.bottom() - 0 + 30 > height()) loupe.moveBottom(at.y() - 54);
        p.setRenderHint(QPainter::SmoothPixmapTransform, false);
        p.drawImage(loupe, m_image.copy(src));
        p.setPen(QPen(Qt::white, 2));
        p.drawRect(loupe);
        p.setPen(QPen(Qt::black, 1));
        p.drawRect(QRect(loupe.topLeft() + QPoint(cells / 2 * zoom, cells / 2 * zoom), QSize(zoom, zoom)));
        const QColor c = colorAt(at);
        const QRect label(loupe.left(), loupe.bottom() + 6, size, 24);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 200));
        p.drawRoundedRect(label, 6, 6);
        p.setBrush(c);
        p.drawEllipse(QRect(label.left() + 6, label.top() + 6, 12, 12));
        p.setPen(Qt::white);
        p.drawText(label.adjusted(24, 0, 0, 0), Qt::AlignVCenter, c.name().toUpper());
    }
    void mouseMoveEvent(QMouseEvent *) override { m_hover = true; update(); }
    void enterEvent(QEnterEvent *) override { activateWindow(); setFocus(); }
    void leaveEvent(QEvent *) override { m_hover = false; update(); }
    void mousePressEvent(QMouseEvent *e) override { finish(e->button() == Qt::LeftButton ? colorAt(e->position().toPoint()) : QColor()); }
    void keyPressEvent(QKeyEvent *e) override { if (e->key() == Qt::Key_Escape) finish(QColor()); }

private:
    void finish(const QColor &c) { if (m_done) { auto d = std::move(m_done); m_done = nullptr; d(c); } }

    Done m_done;
    QPixmap m_shot;
    QImage m_image;
    bool m_hover = false;
};
}
#endif

void Tools::pickColor() {
#ifdef Q_OS_WIN
    // Windows has no color picking service: freeze every screen and let a click choose.
    auto overlays = std::make_shared<QList<QPointer<PickerOverlay>>>();
    auto done = [this, overlays](const QColor &c) {
        for (const auto &o : std::as_const(*overlays)) if (o) o->close();
        if (!c.isValid()) return;
        m_color = c.name().toUpper();
        QGuiApplication::clipboard()->setText(m_color);
        emit colorPicked(m_color);
        emit notice(tr("%1 copied").arg(m_color));
    };
    for (QScreen *screen : QGuiApplication::screens()) overlays->append(new PickerOverlay(screen, done));
    for (const auto &o : std::as_const(*overlays)) o->show();
    if (QScreen *here = QGuiApplication::screenAt(QCursor::pos()))
        for (const auto &o : std::as_const(*overlays))
            if (o->screen() == here) { o->raise(); o->activateWindow(); o->setFocus(); }
    return;
#endif
    Portal::request(kShot, QStringLiteral("PickColor"), {QString()}, {}, this, [this](uint code, const QVariantMap &results) {
        if (code != 0) return;   // cancelled
        const QDBusArgument arg = results.value(QStringLiteral("color")).value<QDBusArgument>();
        double r = 0, g = 0, b = 0;
        arg.beginStructure();
        arg >> r >> g >> b;
        arg.endStructure();
        auto hex = [](double c) { return QStringLiteral("%1").arg(int(std::lround(c * 255)), 2, 16, QLatin1Char('0')); };
        m_color = (QLatin1Char('#') + hex(r) + hex(g) + hex(b)).toUpper();
        QGuiApplication::clipboard()->setText(m_color);
        emit colorPicked(m_color);
        emit notice(tr("%1 copied").arg(m_color));
    });
}

QString Tools::pictureFile(const QString &name) const {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + QStringLiteral("/Lumo");
    QDir().mkpath(dir);
    return dir + QLatin1Char('/') + name + QDateTime::currentDateTime().toString(QStringLiteral(" yyyy-MM-dd HHmmss")) + QStringLiteral(".png");
}

void Tools::screenshot() {
#ifdef Q_OS_WIN
    // Windows' own Snipping Tool, in region mode; the shot lands on the clipboard.
    QDesktopServices::openUrl(QUrl(QStringLiteral("ms-screenclip:")));
    return;
#endif
    if (!QStandardPaths::findExecutable(QStringLiteral("spectacle")).isEmpty()) {
        QProcess::startDetached(QStringLiteral("spectacle"), {QStringLiteral("--region")});
        return;
    }
    Portal::request(kShot, QStringLiteral("Screenshot"), {QString()}, {{QStringLiteral("interactive"), true}}, this,
                    [this](uint code, const QVariantMap &results) {
                        if (code != 0) return;
                        const QUrl uri(results.value(QStringLiteral("uri")).toString());
                        if (uri.isValid()) {
                            addToShelf({uri}, QString());
                            emit notice(tr("Screenshot on the shelf"));
                        }
                    });
}
