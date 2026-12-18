#pragma once

#include <QImage>
#include <QMutex>
#include <QQuickItem>
#include <QRect>
#include <QtQml/qqmlregistration.h>

class QThread;
class QTimer;

// What lies behind the island, as a texture: the desktop and the windows under
// it, copied from the screen a few dozen times a second (Windows only). The
// liquid glass shader (qml/LiquidGlass.qml) bends and frosts it. The island's
// own window is left out of every screen copy while this runs, so it never
// sees itself (that also hides it from screenshots and screen sharing).
class Backdrop : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    // Copy the screen behind this item.
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    // Milliseconds between two copies.
    Q_PROPERTY(int interval READ interval WRITE setInterval NOTIFY intervalChanged)
    // This system can copy the screen without the island: the effect can run.
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    // At least one copy has arrived since the effect started.
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)

public:
    explicit Backdrop(QQuickItem *parent = nullptr);
    ~Backdrop() override;

    bool active() const { return m_active; }
    void setActive(bool on);
    int interval() const { return m_interval; }
    void setInterval(int ms);
    bool available() const { return m_available; }
    bool ready() const { return m_ready; }

    // Called from the capture thread.
    void deliver(const QImage &image);

signals:
    void activeChanged();
    void intervalChanged();
    void availableChanged();
    void readyChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    void restart();
    void stop();
    void exclude(bool on);
    QRect screenRect() const;   // the item on screen, in device pixels

    bool m_active = false;
    int m_interval = 40;
    bool m_available = true;
    bool m_ready = false;
    bool m_excluded = false;
    QThread *m_thread = nullptr;
    QTimer *m_timer = nullptr;
    QTimer *m_geometry = nullptr;

    QMutex m_lock;
    QRect m_rect;          // where to copy from (read by the capture thread)
    QImage m_image;        // the latest copy, waiting for the scene graph
    bool m_fresh = false;
};
