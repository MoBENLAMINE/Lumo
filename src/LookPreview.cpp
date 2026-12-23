#include "LookPreview.h"
#include "Looks.h"

#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlContext>

void LookPreview::componentComplete() {
    QQuickItem::componentComplete();
    QQmlContext *here = qmlContext(this);
    m_engine = new QQmlEngine(this);
    if (QQmlEngine *mine = qmlEngine(this)) m_engine->setImportPathList(mine->importPathList());
    // The little that the shared controls read.
    for (const QString &name : {QStringLiteral("looks"), QStringLiteral("options"), QStringLiteral("shell"), QStringLiteral("stats")})
        m_engine->rootContext()->setContextProperty(name, here ? here->contextProperty(name).value<QObject *>() : nullptr);
    if (QObject *shell = here ? here->contextProperty(QStringLiteral("shell")).value<QObject *>() : nullptr)
        if (shell->metaObject()->indexOfSignal("languageChanged()") >= 0)
            connect(shell, SIGNAL(languageChanged()), m_engine, SLOT(retranslate()), Qt::QueuedConnection);

    QQmlComponent component(m_engine, QUrl(QStringLiteral("qrc:/qt/qml/Lumo/ThemePreview.qml")));
    QObject *made = component.createWithInitialProperties({{QStringLiteral("spec"), m_spec}, {QStringLiteral("accent"), m_accent},
        {QStringLiteral("scene"), m_scene}, {QStringLiteral("picture"), m_picture}, {QStringLiteral("clothes"), m_clothes}});
    m_root = qobject_cast<QQuickItem *>(made);
    if (!m_root) {
        qWarning().noquote() << "Theme preview:" << component.errorString();
        delete made;
        return;
    }
    QQmlEngine::setObjectOwnership(m_root, QQmlEngine::CppOwnership);
    m_root->setParent(m_engine);
    m_root->setParentItem(this);
    m_root->setSize(size());
    connect(m_root, SIGNAL(picked(QString)), this, SIGNAL(picked(QString)));
    dress();
}

void LookPreview::geometryChange(const QRectF &now, const QRectF &before) {
    QQuickItem::geometryChange(now, before);
    if (m_root) m_root->setSize(now.size());
}

void LookPreview::pass(const char *name, const QVariant &value) {
    if (!m_root) return;
    m_root->setProperty(name, value);
    dress();
}

// Texts take the application's font when they are made; those of the preview
// then take the one of its own theme.
void LookPreview::dress() {
    const QString app = QGuiApplication::font().family(), to = m_root->property("family").toString();
    for (QQuickItem *child : m_root->childItems()) {
        if (!m_font.isEmpty() && m_font != to) Looks::setFont(child, m_font, to);
        if (app != to) Looks::setFont(child, app, to);
    }
    m_font = to;
}

void LookPreview::setSpec(const QString &spec) { if (spec == m_spec) return; m_spec = spec; pass("spec", spec); emit specChanged(); }
void LookPreview::setAccent(const QColor &accent) { if (accent == m_accent) return; m_accent = accent; pass("accent", accent); emit accentChanged(); }
void LookPreview::setScene(const QString &scene) { if (scene == m_scene) return; m_scene = scene; pass("scene", scene); emit sceneChanged(); }
void LookPreview::setPicture(const QUrl &picture) { if (picture == m_picture) return; m_picture = picture; pass("picture", picture); emit pictureChanged(); }
void LookPreview::setClothes(const QString &clothes) { if (clothes == m_clothes) return; m_clothes = clothes; pass("clothes", clothes); emit clothesChanged(); }
