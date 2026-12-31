#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

class AgentHub;

// What your agents did, day by day, for the recap: counts only, no text, kept
// on this computer (stats.json next to Lumo's other data).
class Stats : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)
public:
    // "" for `file`: the usual place.
    explicit Stats(AgentHub *hub, const QString &file = {}, QObject *parent = nullptr);
    ~Stats() override;
    int revision() const { return m_revision; }

    void add(const QString &what, const QString &project, int added, int removed, qint64 ms);
    // `days` days ending today: {prompts, tools, edits, added, removed, minutes, done,
    // projects: [{name, minutes}], days: [{day, minutes, prompts}]}.
    Q_INVOKABLE QVariantMap recap(int days) const;
    // Sessions finished since Lumo counts, for the wardrobe.
    Q_INVOKABLE int finished() const;

signals:
    void changed();

private:
    void save();
    QString m_file;
    QJsonObject m_days;
    QTimer m_later;
    int m_revision = 0;
};
