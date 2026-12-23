#include "Backdrop.h"

#include <QMutexLocker>
#include <QQuickWindow>
#include <QSGSimpleTextureNode>
#include <QThread>
#include <QTimer>

#include <algorithm>
#include <memory>

#ifdef Q_OS_WIN
#include <windows.h>
#ifndef WDA_EXCLUDEFROMCAPTURE
#define WDA_EXCLUDEFROMCAPTURE 0x00000011
#endif

namespace {
constexpr int kStillMs = 200; // between two looks while nothing moves behind the island

// One copy of the screen, at half its size (the glass frosts it anyway). The
// device contexts and the bitmap are kept from one copy to the next.
class Grabber {
public:
    ~Grabber() { release(); }

    QImage grab(const QRect &r) {
        const int w = std::max(1, r.width() / 2), h = std::max(1, r.height() / 2);
        if (!m_mem || w != m_w || h != m_h) {
            release();
            HDC screen = GetDC(nullptr);
            m_mem = CreateCompatibleDC(screen);
            BITMAPINFO info = {};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = w;
            info.bmiHeader.biHeight = -h;   // top-down rows
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            info.bmiHeader.biCompression = BI_RGB;
            m_bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &m_bits, nullptr, 0);
            ReleaseDC(nullptr, screen);
            if (!m_mem || !m_bitmap || !m_bits) {
                release();
                return {};
            }
            m_old = SelectObject(m_mem, m_bitmap);
            SetStretchBltMode(m_mem, HALFTONE);
            SetBrushOrgEx(m_mem, 0, 0, nullptr);
            m_w = w;
            m_h = h;
        }
        HDC screen = GetDC(nullptr);
        const bool ok = StretchBlt(m_mem, 0, 0, w, h, screen, r.x(), r.y(), r.width(), r.height(), SRCCOPY);
        ReleaseDC(nullptr, screen);
        GdiFlush();
        if (!ok) return {};
        // GDI leaves the alpha byte at 0: the conversion makes every pixel opaque.
        return QImage(static_cast<const uchar *>(m_bits), w, h, w * 4, QImage::Format_RGB32)
            .convertToFormat(QImage::Format_ARGB32_Premultiplied);
    }

private:
    void release() {
        if (m_mem && m_old) SelectObject(m_mem, m_old);
        if (m_bitmap) DeleteObject(m_bitmap);
        if (m_mem) DeleteDC(m_mem);
        m_mem = nullptr;
        m_bitmap = nullptr;
        m_old = nullptr;
        m_bits = nullptr;
        m_w = m_h = 0;
    }

    HDC m_mem = nullptr;
    HBITMAP m_bitmap = nullptr;
    HGDIOBJ m_old = nullptr;
    void *m_bits = nullptr;
    int m_w = 0, m_h = 0;
};
}
#endif

Backdrop::Backdrop(QQuickItem *parent) : QQuickItem(parent) {
    setFlag(ItemHasContents, true);
#ifndef Q_OS_WIN
    m_available = false;   // Wayland and X11 don't let an app look behind itself
#endif
    m_geometry = new QTimer(this);
    connect(m_geometry, &QTimer::timeout, this, [this] {
        const QRect r = screenRect();
        QMutexLocker lock(&m_lock);
        m_rect = r;
    });
}

Backdrop::~Backdrop() {
    stop();
}

void Backdrop::setActive(bool on) {
    if (on == m_active) return;
    m_active = on;
    restart();
    emit activeChanged();
}

void Backdrop::setInterval(int ms) {
    ms = std::clamp(ms, 15, 1000);
    if (ms == m_interval) return;
    {
        QMutexLocker lock(&m_lock);
        m_interval = ms;
    }
    if (m_timer) QMetaObject::invokeMethod(m_timer, "start", Qt::QueuedConnection, Q_ARG(int, m_interval));
    if (m_geometry->isActive()) m_geometry->start(m_interval);
    emit intervalChanged();
}

QRect Backdrop::screenRect() const {
#ifdef Q_OS_WIN
    QQuickWindow *w = window();
    if (!w || !isVisible() || width() < 1 || height() < 1) return {};
    RECT wr;
    if (!GetWindowRect(reinterpret_cast<HWND>(w->winId()), &wr)) return {};
    const qreal dpr = w->devicePixelRatio();
    const QRectF in = mapRectToScene(boundingRect());
    QRect r(QPoint(wr.left + qRound(in.left() * dpr), wr.top + qRound(in.top() * dpr)),
            QSize(qRound(in.width() * dpr), qRound(in.height() * dpr)));
    // Nothing above the window's top (the screen edge) is worth copying.
    if (r.top() < wr.top) r.setTop(wr.top);
    return r.isValid() ? r : QRect();
#else
    return {};
#endif
}

void Backdrop::exclude(bool on) {
#ifdef Q_OS_WIN
    QQuickWindow *w = window();
    if (!w || on == m_excluded) return;
    const HWND hwnd = reinterpret_cast<HWND>(w->winId());
    if (SetWindowDisplayAffinity(hwnd, on ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE)) {
        m_excluded = on;
    } else if (on && m_available) {
        // Before Windows 10 2004 a window can't leave itself out of a copy.
        m_available = false;
        emit availableChanged();
    }
#else
    Q_UNUSED(on)
#endif
}

void Backdrop::stop() {
    m_geometry->stop();
    if (m_thread) {
        QMetaObject::invokeMethod(m_timer, "stop", Qt::BlockingQueuedConnection);
        m_thread->quit();
        m_thread->wait();
        delete m_thread;   // its finished() signal already took the timer away
        m_thread = nullptr;
        m_timer = nullptr;
    }
    exclude(false);
    {
        QMutexLocker lock(&m_lock);
        m_image = {};
        m_fresh = false;
    }
    if (m_ready) {
        m_ready = false;
        emit readyChanged();
    }
    update();
}

void Backdrop::restart() {
    stop();
#ifdef Q_OS_WIN
    if (!m_active || !m_available || !window() || !isVisible()) return;
    exclude(true);
    if (!m_available) return;
    {
        const QRect r = screenRect();
        QMutexLocker lock(&m_lock);
        m_rect = r;
    }
    m_geometry->start(m_interval);

    m_thread = new QThread();
    m_thread->setObjectName(QStringLiteral("Lumo backdrop"));
    m_timer = new QTimer();
    m_timer->setTimerType(Qt::PreciseTimer);
    m_timer->moveToThread(m_thread);
    auto grabber = std::make_shared<Grabber>();
    // Nothing moves behind the island most of the time: a copy like the last one
    // isn't drawn again, and after a second of those Lumo only looks now and then.
    connect(m_timer, &QTimer::timeout, m_timer, [this, grabber, timer = m_timer, last = QImage(), still = 0]() mutable {
        QRect r;
        int interval;
        {
            QMutexLocker lock(&m_lock);
            r = m_rect;
            interval = m_interval;
        }
        if (r.isEmpty()) return;
        const QImage image = grabber->grab(r);
        if (image.isNull()) return;
        const bool same = image == last;
        still = same ? still + interval : 0;
        const int next = still >= 1000 ? std::max(interval, kStillMs) : interval;
        if (timer->interval() != next) timer->setInterval(next);
        if (same) return;
        last = image;
        deliver(image);
    });
    connect(m_thread, &QThread::finished, m_timer, &QObject::deleteLater);
    m_thread->start(QThread::LowPriority);
    QMetaObject::invokeMethod(m_timer, "start", Qt::QueuedConnection, Q_ARG(int, m_interval));
#endif
}

void Backdrop::deliver(const QImage &image) {
    {
        QMutexLocker lock(&m_lock);
        m_image = image;
        m_fresh = true;
    }
    QMetaObject::invokeMethod(this, [this] {
        if (!m_active) return;
        if (!m_ready) {
            m_ready = true;
            emit readyChanged();
        }
        update();
    }, Qt::QueuedConnection);
}

QSGNode *Backdrop::updatePaintNode(QSGNode *old, UpdatePaintNodeData *) {
    auto *node = static_cast<QSGSimpleTextureNode *>(old);
    QImage image;
    bool fresh = false;
    {
        QMutexLocker lock(&m_lock);
        if (m_fresh) {
            image = m_image;
            m_fresh = false;
            fresh = true;
        } else if (m_image.isNull()) {
            delete node;   // stopped: nothing to show
            return nullptr;
        }
    }
    if (fresh && !image.isNull()) {
        QSGTexture *texture = window()->createTextureFromImage(image);
        if (!texture) return node;
        texture->setFiltering(QSGTexture::Linear);
        if (!node) {
            node = new QSGSimpleTextureNode();
            node->setOwnsTexture(true);   // the old texture goes with each new one
            node->setFiltering(QSGTexture::Linear);
        }
        node->setTexture(texture);
    }
    if (node) node->setRect(boundingRect());
    return node;
}

void Backdrop::itemChange(ItemChange change, const ItemChangeData &value) {
    QQuickItem::itemChange(change, value);
    if ((change == ItemSceneChange || change == ItemVisibleHasChanged) && m_active) restart();
}
