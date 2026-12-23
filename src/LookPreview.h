#pragma once

#include <QQmlEngine>
#include <QQuickItem>
#include <QUrl>

// The preview of Settings → Themes: a small island in a theme you haven't put on
// yet. What QML calls Ui is one object for a whole engine, so this one has an
// engine of its own, where Ui wears the theme you are trying
// (qml/ThemePreview.qml), while everything around keeps yours.
class LookPreview : public QQuickItem {
    Q_OBJECT
    QML_ELEMENT
    // The resolved theme, as JSON (Themes.resolve), and its accent today.
    Q_PROPERTY(QString spec MEMBER m_spec WRITE setSpec NOTIFY specChanged)
    Q_PROPERTY(QColor accent MEMBER m_accent WRITE setAccent NOTIFY accentChanged)
    // agents | request | music | controls | pill | settings
    Q_PROPERTY(QString scene MEMBER m_scene WRITE setScene NOTIFY sceneChanged)
    Q_PROPERTY(QUrl picture MEMBER m_picture WRITE setPicture NOTIFY pictureChanged)
    // What Lumo wears in it: "head,outfit".
    Q_PROPERTY(QString clothes MEMBER m_clothes WRITE setClothes NOTIFY clothesChanged)
public:
    explicit LookPreview(QQuickItem *parent = nullptr) : QQuickItem(parent) {}

    void setSpec(const QString &spec);
    void setAccent(const QColor &accent);
    void setScene(const QString &scene);
    void setPicture(const QUrl &picture);
    void setClothes(const QString &clothes);

signals:
    void specChanged();
    void accentChanged();
    void sceneChanged();
    void pictureChanged();
    void clothesChanged();
    // A page of the small island was clicked.
    void picked(const QString &scene);

protected:
    void componentComplete() override;
    void geometryChange(const QRectF &now, const QRectF &before) override;

private:
    void pass(const char *name, const QVariant &value);
    void dress();

    QString m_spec, m_scene = QStringLiteral("agents"), m_clothes, m_font;
    QColor m_accent;
    QUrl m_picture;
    QQmlEngine *m_engine = nullptr;
    QQuickItem *m_root = nullptr;
};
