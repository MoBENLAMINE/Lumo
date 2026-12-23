// Temporary: finds which item keeps the island redrawing on Windows.
#include <QElapsedTimer>
#include <QEventLoop>
#include <QGenericPlugin>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSet>
#include <QTimer>
#include <atomic>
#include <functional>

struct Probe : QObject {
    QQuickWindow *w = nullptr;
    std::atomic<int> frames{0};
    void wait(int ms) { QEventLoop l; QTimer::singleShot(ms, &l, &QEventLoop::quit); l.exec(); }
    double fps(int ms = 1000) { wait(250); frames = 0; QElapsedTimer t; t.start(); wait(ms); return frames * 1000.0 / t.elapsed(); }
    QString name(QObject *o) {
        auto *x = qmlContext(o);
        return QString::fromLatin1(o->metaObject()->className()).section("_QML", 0, 0) + "@" + (x && x->isValid() ? x->baseUrl().fileName() : QString());
    }
    QString box(QQuickItem *i) { return QString("[%1,%2 %3x%4]").arg(i->x()).arg(i->y()).arg(i->width()).arg(i->height()); }
    void anims() {
        QSet<QObject *> seen; int n = 0;
        std::function<void(QObject *, QString)> go = [&](QObject *o, QString p) {
            if (!o || seen.contains(o)) return;
            seen << o;
            const QString c = o->metaObject()->className();
            if (c.contains("Animat") && !qobject_cast<QQuickItem *>(o) && o->property("running").toBool()) { n++; qWarning().noquote() << "PROBE running" << c << "loops" << o->property("loops").toInt() << p; }
            const QString pp = p.section('>', -4) + ">" + name(o);
            const QObjectList kids = o->children();
            for (auto *k : kids) go(k, pp);
            if (auto *it = qobject_cast<QQuickItem *>(o)) { const auto its = it->childItems(); for (auto *k : its) go(k, pp); }
        };
        go(w, ""); go(w->contentItem(), "");
        qWarning().noquote() << "PROBE animations running:" << n;
    }
    void hunt(QQuickItem *in, int depth) {
        const auto kids = in->childItems();
        for (auto *k : kids) {
            if (!k->isVisible()) continue;
            const auto was = k->property("visible");
            k->setVisible(false);
            const double f = fps(600);
            k->setVisible(was.toBool());
            if (f < 20) {
                qWarning().noquote() << "PROBE" << QString(depth * 2, ' ') << name(k) << box(k) << "hidden ->" << f << "fps";
                if (depth < 14) hunt(k, depth + 1);
                return;
            }
        }
        qWarning().noquote() << "PROBE" << QString(depth * 2, ' ') << "no single child of" << name(in) << "stops it";
    }
    void run() {
        for (auto *t : QGuiApplication::topLevelWindows())
            if (auto *q = qobject_cast<QQuickWindow *>(t); q && q->title() == "Lumo") w = q;
        if (!w) { qWarning("PROBE no window"); return; }
        connect(w, &QQuickWindow::afterRendering, this, [this] { ++frames; }, Qt::DirectConnection);
        QQmlExpression e(qmlContext(w), w, "win.mode + ' ' + win.mood + ' body ' + win.bodyW + 'x' + win.bodyH + ' target ' + win.targetW + 'x' + win.targetH");
        qWarning().noquote() << "PROBE state" << e.evaluate().toString() << "dpr" << w->devicePixelRatio();
        const double f = fps(2000);
        qWarning().noquote() << "PROBE frames per second" << f;
        anims();
        if (f > 20) hunt(w->contentItem(), 0);
        qWarning("PROBE done");
    }
};
class ProbePlugin : public QGenericPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QGenericPluginFactoryInterface_iid FILE "probe.json")
public:
    QObject *create(const QString &, const QString &) override { auto *p = new Probe; QTimer::singleShot(15000, p, [p] { p->run(); }); return p; }
};
#include "probe.moc"
