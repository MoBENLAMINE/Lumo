#include "Sounds.h"

#include <QAudioDevice>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMediaDevices>
#include <QProcess>
#include <QSettings>
#include <QSoundEffect>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QtEndian>

#include <cmath>
#include <functional>
#include <vector>

namespace {
constexpr int kRate = 44100;

struct Note {
    double start, length, freq, freqEnd, gain;
    double vibrato = 0; // Hz of wobble depth
};

// Soft bell-ish voice: sine plus a quiet octave, fast attack, exponential decay.
std::vector<float> render(const std::vector<Note> &notes) {
    double end = 0;
    for (const auto &n : notes) end = std::max(end, n.start + n.length);
    std::vector<float> out(size_t((end + 0.05) * kRate), 0.f);
    for (const auto &n : notes) {
        double phase = 0;
        const size_t from = size_t(n.start * kRate), count = size_t(n.length * kRate);
        for (size_t i = 0; i < count && from + i < out.size(); ++i) {
            const double t = double(i) / kRate, k = t / n.length;
            double f = n.freq * std::pow(n.freqEnd / n.freq, k);
            if (n.vibrato > 0) f += n.vibrato * std::sin(2 * M_PI * 18 * t);
            phase += 2 * M_PI * f / kRate;
            const double env = std::min(1.0, t / 0.006) * std::exp(-4.2 * k);
            out[from + i] += float(n.gain * env * (std::sin(phase) + 0.18 * std::sin(2 * phase) + 0.05 * std::sin(3 * phase)));
        }
    }
    return out;
}

QByteArray wav(const std::vector<float> &samples) {
    QByteArray data;
    data.resize(qsizetype(samples.size() * 2));
    auto *p = reinterpret_cast<qint16 *>(data.data());
    for (size_t i = 0; i < samples.size(); ++i) p[i] = qToLittleEndian(qint16(std::clamp(samples[i], -1.f, 1.f) * 32000));
    QByteArray h;
    auto u32 = [&h](quint32 v) { v = qToLittleEndian(v); h.append(reinterpret_cast<const char *>(&v), 4); };
    auto u16 = [&h](quint16 v) { v = qToLittleEndian(v); h.append(reinterpret_cast<const char *>(&v), 2); };
    h.append("RIFF"); u32(quint32(36 + data.size())); h.append("WAVEfmt ");
    u32(16); u16(1); u16(1); u32(kRate); u32(kRate * 2); u16(2); u16(16);
    h.append("data"); u32(quint32(data.size()));
    return h + data;
}

double note(double semitonesFromA4) { return 440.0 * std::pow(2.0, semitonesFromA4 / 12.0); }

const QHash<QString, std::vector<Note>> &recipes() {
    static const QHash<QString, std::vector<Note>> r = {
        {QStringLiteral("hello"), {{0, .16, note(3), note(3), .35}, {.09, .16, note(7), note(7), .35}, {.18, .3, note(10), note(10), .35}}},
        // Lumo says hello at launch: one piece that follows the whole greeting (Island.qml's
        // greetFx, which starts it). The island opens on a rising swell; Lumo pops out at
        // 0.28 s and light scatters as chimes; a "ta-da" when it smiles at 0.95 s; the arm
        // rises at 1.8 s; a "hi" on each wave (2.19, 2.53, 2.87 s); a falling swell as the island
        // closes at 3.3 s. A soft bed runs underneath, so it never goes quiet.
        {QStringLiteral("greet"), {
            {0.00, .45, note(-9), note(3), .14}, {0.05, .40, note(-2), note(10), .07},
            {0.28, .09, note(15), note(22), .26},
            {0.33, .14, note(27), note(27), .10}, {0.39, .14, note(31), note(31), .09}, {0.45, .14, note(34), note(34), .09},
            {0.51, .14, note(29), note(29), .08}, {0.57, .14, note(36), note(36), .07}, {0.63, .14, note(32), note(32), .07},
            {0.71, .14, note(39), note(39), .06}, {0.79, .14, note(34), note(34), .05}, {0.88, .16, note(31), note(31), .04},
            {0.95, .13, note(10), note(10), .26}, {1.06, .55, note(15), note(15), .30, 3}, {1.06, .55, note(19), note(19), .12},
            {1.12, .70, note(22), note(22), .05},
            // a soft bed under everything, so the greeting never goes quiet
            {1.30, .80, note(7), note(7), .05}, {1.90, 1.0, note(-2), note(-2), .045}, {2.80, 1.0, note(3), note(3), .04},
            // a little "mm?" before the arm rises, then the arm rises
            {1.55, .35, note(10), note(12), .08},
            {1.80, .26, note(3), note(12), .13},
            // "hi", "hi", "hi!" on each wave, each with a twinkle after it
            {2.15, .12, note(14), note(17), .22}, {2.30, .18, note(29), note(29), .05},
            {2.49, .12, note(15), note(19), .22}, {2.64, .18, note(31), note(31), .05},
            {2.66, .20, note(19), note(19), .06},
            {2.83, .22, note(17), note(22), .24}, {3.02, .22, note(34), note(34), .05},
            {3.05, .30, note(22), note(19), .05}, {3.15, .25, note(15), note(15), .06},
            {3.30, .55, note(10), note(-2), .12},
        }},
        // Lumo says goodbye when you quit it: follows Island.qml's farewellFx. A soft swell
        // as the island opens; a pop as Lumo appears (0.18 s); the arm rises (0.5 s); a
        // falling "bye" on each wave (0.85, 1.19, 1.53 s); a wink (2.0 s); the light gathers
        // back into Lumo as it shrinks away (2.45 s); a last low note as the island closes.
        {QStringLiteral("bye"), {
            {0.00, .35, note(-9), note(3), .12}, {0.04, .30, note(-2), note(10), .06},
            {0.18, .09, note(15), note(22), .22},
            {0.50, .22, note(3), note(12), .12},
            {0.85, .14, note(19), note(14), .22}, {0.99, .18, note(31), note(31), .05},
            {1.19, .14, note(17), note(12), .22}, {1.33, .18, note(29), note(29), .05},
            {1.53, .20, note(15), note(10), .24}, {1.70, .22, note(27), note(27), .05},
            // a soft bed under the waves
            {0.90, .80, note(3), note(3), .04}, {1.70, .80, note(-2), note(-2), .04},
            {2.00, .06, note(19), note(26), .18}, {2.07, .22, note(31), note(31), .08},
            {2.45, .14, note(34), note(34), .08}, {2.53, .14, note(31), note(31), .07}, {2.61, .14, note(27), note(27), .07},
            {2.69, .14, note(22), note(22), .06}, {2.77, .16, note(19), note(19), .06},
            {2.45, .50, note(10), note(-14), .12},
            {3.00, .60, note(-2), note(-2), .08}, {3.00, .70, note(-9), note(-9), .05},
        }},
        {QStringLiteral("attention"), {{0, .22, note(12), note(12), .4}, {.16, .4, note(19), note(19), .4}}},
        {QStringLiteral("done"), {{0, .14, note(3), note(3), .3}, {.07, .14, note(7), note(7), .3}, {.14, .14, note(10), note(10), .3}, {.21, .45, note(15), note(15), .35}}},
        {QStringLiteral("error"), {{0, .22, note(5), note(5), .35}, {.14, .4, note(0), note(-1), .35}}},
        {QStringLiteral("poke"), {{0, .18, note(14), note(7), .45, 25}}},
        // more pokes, picked at random so a poke never sounds the same twice in a row
        {QStringLiteral("ouch"), {{0, .16, note(19), note(10), .38, 30}}},
        {QStringLiteral("giggle"), {{0, .07, note(17), note(19), .25}, {.09, .07, note(19), note(21), .22}, {.18, .09, note(21), note(24), .2}}},
        // falling asleep: a soft, low, wobbly snore, twice
        {QStringLiteral("snore"), {{0, .9, note(-17), note(-21), .2, 6}, {1.0, .7, note(-14), note(-19), .14, 6}}},
        // waking up: a yawn that slides down
        {QStringLiteral("yawn"), {{0, .25, note(5), note(12), .22}, {.2, .7, note(12), note(0), .26, 4}}},
        // petted: a warm "aww"
        {QStringLiteral("love"), {{0, .18, note(12), note(12), .28, 5}, {.14, .45, note(19), note(19), .3, 5}, {.16, .45, note(24), note(24), .08}}},
        {QStringLiteral("wink"), {{0, .06, note(19), note(26), .22}, {.07, .25, note(31), note(31), .12}}},
        {QStringLiteral("dizzy"), {{0, .7, note(10), note(2), .35, 60}}},
        // Claude finished: a bright rising chime with a sparkle on top.
        {QStringLiteral("finish"), {{0, .13, note(15), note(15), .30}, {.075, .13, note(19), note(19), .30}, {.15, .13, note(22), note(22), .30},
                                    {.225, .6, note(27), note(27), .36}, {.30, .35, note(39), note(39), .10}, {.39, .3, note(34), note(34), .08}}},
        // Claude needs you: "dum-DING?", twice, the second note bending up like a question.
        {QStringLiteral("needs"), {{0, .22, note(14), note(14), .40}, {.13, .55, note(21), note(22.5), .45},
                                   {.78, .2, note(14), note(14), .22}, {.91, .45, note(21), note(22.5), .25}}},
        // the charger: plugged in, a quick rising "power up" with a spark on top;
        // pulled out, the same two notes falling, softer
        {QStringLiteral("plug"), {{0, .1, note(7), note(7), .3}, {.08, .1, note(12), note(12), .3}, {.16, .32, note(19), note(19), .32},
                                  {.18, .3, note(31), note(31), .06}}},
        {QStringLiteral("unplug"), {{0, .12, note(19), note(19), .28}, {.1, .34, note(12), note(7), .28}}},
        {QStringLiteral("pop"), {{0, .07, note(17), note(24), .25}}},
        {QStringLiteral("send"), {{0, .12, note(7), note(19), .25}}},
        {QStringLiteral("reply"), {{0, .1, note(14), note(14), .2}, {.07, .16, note(19), note(19), .2}}},
    };
    return r;
}
}

Sounds::Sounds(QObject *parent) : QObject(parent) {
    QSettings s;
    m_muted = s.value(QStringLiteral("sound/muted"), false).toBool();
    m_volume = s.value(QStringLiteral("sound/volume"), 0.6).toDouble();
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/sounds");
    const QString custom = QDir::homePath() + QStringLiteral("/.config/lumo/sounds");
    QDir().mkpath(cache);
    const auto &all = recipes();
    for (auto it = all.begin(); it != all.end(); ++it) {
        QString path = custom + QLatin1Char('/') + it.key() + QStringLiteral(".wav");
        if (!QFile::exists(path)) {
            path = cache + QLatin1Char('/') + it.key() + QStringLiteral(".wav");
            QFile f(path);
            if (f.open(QIODevice::WriteOnly)) f.write(wav(render(it.value())));
        }
        auto *fx = new QSoundEffect(this);
        fx->setSource(QUrl::fromLocalFile(path));
        fx->setVolume(float(m_volume));
        m_effects.insert(it.key(), fx);
    }
    // A new default output (the sound server came up, headphones were
    // plugged in, you picked another one): the sounds go there.
    m_devices = new QMediaDevices(this);
    connect(m_devices, &QMediaDevices::audioOutputsChanged, this, &Sounds::followDefaultOutput);
    followDefaultOutput();
}

void Sounds::followDefaultOutput() {
    const QAudioDevice out = QMediaDevices::defaultAudioOutput();
    if (out.isNull()) return; // no output yet: keep what we have until one shows up
    for (auto *fx : std::as_const(m_effects))
        if (fx->audioDevice() != out) fx->setAudioDevice(out);
}

void Sounds::setMuted(bool m) {
    if (m == m_muted) return;
    m_muted = m;
    QSettings().setValue(QStringLiteral("sound/muted"), m);
    emit mutedChanged();
}

void Sounds::setVolume(double v) {
    m_volume = std::clamp(v, 0.0, 1.0);
    for (auto *fx : std::as_const(m_effects)) fx->setVolume(float(m_volume));
    QSettings().setValue(QStringLiteral("sound/volume"), m_volume);
    emit volumeChanged();
}

void Sounds::stop(const QString &name) {
    if (auto *fx = m_effects.value(name)) fx->stop();
}

void Sounds::play(const QString &name) {
    if (m_muted) return;
    auto *fx = m_effects.value(name);
    if (!fx) return;
    // The default output may have changed without a notice reaching us.
    followDefaultOutput();
    fx->play();
    if (!m_healed) {
        m_healed = true;
        QTimer::singleShot(400, this, &Sounds::healStream); // the stream exists once playback started
    }
}

void Sounds::healStream() {
    auto *p = new QProcess(this);
    connect(p, &QProcess::finished, this, [p] {
        p->deleteLater();
        const QJsonArray inputs = QJsonDocument::fromJson(p->readAllStandardOutput()).array();
        for (const QJsonValue &v : inputs) {
            const QJsonObject s = v.toObject();
            const QJsonObject props = s.value(QStringLiteral("properties")).toObject();
            if (props.value(QStringLiteral("application.process.id")).toVariant().toLongLong() != QCoreApplication::applicationPid())
                continue;
            const QString id = QString::number(s.value(QStringLiteral("index")).toInt());
            int loudest = 0;
            const QJsonObject vol = s.value(QStringLiteral("volume")).toObject();
            for (auto it = vol.begin(); it != vol.end(); ++it)
                loudest = std::max(loudest, it.value().toObject().value(QStringLiteral("value_percent")).toString().remove(QLatin1Char('%')).trimmed().toInt());
            if (s.value(QStringLiteral("mute")).toBool())
                QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-sink-input-mute"), id, QStringLiteral("0")});
            if (loudest < 5)
                QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-sink-input-volume"), id, QStringLiteral("100%")});
        }
    });
    connect(p, &QProcess::errorOccurred, p, [p](QProcess::ProcessError e) { if (e == QProcess::FailedToStart) p->deleteLater(); });
    p->start(QStringLiteral("pactl"), {QStringLiteral("-f"), QStringLiteral("json"), QStringLiteral("list"), QStringLiteral("sink-inputs")});
}
