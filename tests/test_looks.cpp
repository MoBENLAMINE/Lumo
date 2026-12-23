// The themes: what an older Lumo's settings become, what is kept and read back,
// and the choices themselves (qml/Themes.js), run in a bare JavaScript engine.
// No window, no real settings.
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include "Looks.h"
#include "Prefs.h"

class TestLooks : public QObject {
    Q_OBJECT

    QTemporaryDir m_dir;
    QJSEngine m_js;

    static void set(const char *key, const QVariant &value) { QSettings().setValue(QLatin1String(key), value); }
    // JSON is written with ' here, to stay readable (and moc loses its way in raw strings).
    static QString q(const char *json) { return QString::fromUtf8(json).replace(QLatin1Char('\''), QLatin1Char('"')); }
    static QJsonObject object(const QString &json) { return QJsonDocument::fromJson(json.toUtf8()).object(); }
    QUrl file(const char *name) const { return QUrl::fromLocalFile(m_dir.path() + QLatin1Char('/') + QLatin1String(name)); }

    // What an expression gives, as JSON; an error shows as "error: …".
    QString js(const QString &code) {
        const QJSValue v = m_js.evaluate(QStringLiteral("JSON.stringify(") + code + QStringLiteral(")"));
        return v.isError() ? QStringLiteral("error: ") + v.toString() : v.toString();
    }
    QString js(const char *code) { return js(QString::fromUtf8(code)); }

    void presetRows() {
        QTest::addColumn<QString>("id");
        QTest::addColumn<bool>("dark");
        const QJSValue presets = m_js.globalObject().property(QStringLiteral("presets"));
        const int count = presets.property(QStringLiteral("length")).toInt();
        QVERIFY(count > 0);
        for (int i = 0; i < count; ++i) {
            const QString id = presets.property(quint32(i)).property(QStringLiteral("id")).toString();
            QTest::newRow(qPrintable(id + QStringLiteral(" dark"))) << id << true;
            QTest::newRow(qPrintable(id + QStringLiteral(" light"))) << id << false;
        }
    }

private slots:
    void initTestCase() {
        QVERIFY(m_dir.isValid());
        QStandardPaths::setTestModeEnabled(true);
        QCoreApplication::setOrganizationName(QStringLiteral("lumo-test"));
        QCoreApplication::setApplicationName(QStringLiteral("looks"));
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_dir.path() + QStringLiteral("/config"));

        QFile f(QStringLiteral(LUMO_SOURCE_DIR "/qml/Themes.js"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readLine().trimmed(), QByteArray(".pragma library"));   // QML's, not JavaScript's
        const QJSValue loaded = m_js.evaluate(QString::fromUtf8(f.readAll()), QStringLiteral("Themes.js"), 2);
        QVERIFY2(!loaded.isError(), qPrintable(loaded.toString()));
        // The same "chance" at every run.
        m_js.evaluate(QStringLiteral("var seed = 1; Math.random = function () { seed = (seed * 16807) % 2147483647; return seed / 2147483647 }"));
        // The pairs of a look that don't read, by name.
        m_js.evaluate(QStringLiteral(
            "function failing(l, dark) { return checks(resolve(l, dark)).filter(function (c) { return !(c.ratio >= c.need) })"
            ".map(function (c) { return c.key + ' on ' + c.on + ' ' + c.ratio.toFixed(2) + ' < ' + c.need }) }"));
    }
    void init() { QSettings().clear(); }

    // ------------------------------------------------------------ from an older Lumo

    void migrates_data() {
        QTest::addColumn<QVariantMap>("old");
        QTest::addColumn<QString>("mode");
        QTest::addColumn<QString>("look");   // empty: nothing to keep
        const auto s = [](const char *t) { return QString::fromLatin1(t); };
        const auto theme = [&](const char *t) { return QVariantMap{{s("look/theme"), s(t)}}; };
        QTest::newRow("nothing") << QVariantMap() << s("system") << QString();
        QTest::newRow("dark") << theme("dark") << s("dark") << QString();
        QTest::newRow("light") << theme("light") << s("light") << QString();
        QTest::newRow("glass") << theme("glass") << s("dark") << q("{'base':'glass','shared':{},'dark':{},'light':{}}");
        QTest::newRow("starfall") << theme("starfall") << s("dark") << q("{'base':'starfall','shared':{},'dark':{},'light':{}}");
        QTest::newRow("unknown") << theme("neon") << s("system") << QString();
        QTest::newRow("Claude's accent, opaque") << QVariantMap{{s("look/accent"), s("claude")}, {s("look/opacity"), 1.0}} << s("system") << QString();
        QTest::newRow("accent from KDE") << QVariantMap{{s("look/theme"), s("dark")}, {s("look/accent"), s("kde")}} << s("dark")
            << q("{'base':'classic','shared':{'accentSource':'kde'},'dark':{},'light':{}}");
        QTest::newRow("accent of one's own") << QVariantMap{{s("look/accent"), s("custom")}, {s("look/customAccent"), s("#12ab9f")}} << s("system")
            << q("{'base':'classic','shared':{'accentSource':'custom','customAccent':'#12ab9f'},'dark':{},'light':{}}");
        QTest::newRow("see-through") << QVariantMap{{s("look/theme"), s("light")}, {s("look/opacity"), 0.75}} << s("light")
            << q("{'base':'classic','shared':{'opacity':0.75},'dark':{},'light':{}}");
        QTest::newRow("dark background") << QVariantMap{{s("look/theme"), s("custom")}, {s("look/customBackground"), s("#204060")}} << s("dark")
            << q("{'base':'classic','shared':{},'dark':{'bg':'#204060','bg2':'#1c3853','card':'#2b5682','control':'#366da3'},'light':{}}");
        QTest::newRow("light background") << QVariantMap{{s("look/theme"), s("custom")}, {s("look/customBackground"), s("#f0e0d0")}} << s("light")
            << q("{'base':'classic','shared':{},'dark':{},'light':{'bg':'#f0e0d0','bg2':'#d1c3b5'}}");
        // A background is only used by the theme "custom".
        QTest::newRow("unused background") << QVariantMap{{s("look/theme"), s("dark")}, {s("look/customBackground"), s("#f0e0d0")}} << s("dark") << QString();
    }
    void migrates() {
        QFETCH(QVariantMap, old);
        QFETCH(QString, mode);
        QFETCH(QString, look);
        for (auto it = old.cbegin(); it != old.cend(); ++it) QSettings().setValue(it.key(), it.value());
        Prefs prefs;
        const Looks looks(&prefs);
        QCOMPARE(looks.mode(), mode);
        QCOMPARE(object(looks.current()), object(look));
        QCOMPARE(looks.current().isEmpty(), look.isEmpty());
        // Every choice made of it is one Themes.js knows: nothing is dropped.
        if (look.isEmpty()) return;
        const QJsonObject read = object(js(QStringLiteral("look(%1)").arg(looks.current())));
        const QJsonObject kept = object(look);
        for (const char *half : {"base", "shared", "dark", "light"}) QCOMPARE(read.value(QLatin1String(half)), kept.value(QLatin1String(half)));
    }
    void migratesOnce() {
        set("look/theme", "glass");
        Prefs prefs;
        { Looks looks(&prefs); looks.setMode(QStringLiteral("light")); looks.setCurrent(q("{'base':'zellige'}")); }
        const Looks again(&prefs);
        QCOMPARE(again.mode(), QStringLiteral("light"));
        QCOMPARE(again.current(), q("{'base':'zellige'}"));
    }

    // ------------------------------------------------------------ what is kept

    void keepsTheMode() {
        Prefs prefs;
        {
            Looks looks(&prefs);
            QSignalSpy changed(&looks, &Looks::changed), dark(&looks, &Looks::darkChanged);
            looks.setMode(QStringLiteral("dark"));
            QVERIFY(looks.dark());
            changed.clear(); dark.clear();
            looks.setMode(QStringLiteral("light"));
            QVERIFY(!looks.dark());
            QCOMPARE(changed.size(), 1);
            QCOMPARE(dark.size(), 1);
            looks.setMode(QStringLiteral("light"));   // already
            for (const char *bad : {"", "sepia", "Dark"}) looks.setMode(QLatin1String(bad));
            QCOMPARE(looks.mode(), QStringLiteral("light"));
            QCOMPARE(changed.size(), 1);
        }
        Looks again(&prefs);
        QCOMPARE(again.mode(), QStringLiteral("light"));
        QVERIFY(!again.dark());
        again.setMode(QStringLiteral("dark"));
        QVERIFY(again.dark());
    }
    void refusesAnUnknownModeInTheSettings() {
        set("theme/mode", "sepia");
        Prefs prefs;
        Looks looks(&prefs);
        QCOMPARE(looks.mode(), QStringLiteral("system"));
        set("theme/mode", "sepia");
        looks.reload();
        QCOMPARE(looks.mode(), QStringLiteral("system"));
    }
    void keepsThemes() {
        const QString current = q("{'base':'zellige','name':'Fès, “la nuit”','shared':{'radius':4},'dark':{'bg':'#101820'},'light':{}}");
        const QString mine = QStringLiteral("[") + current + q(",{'base':'synthe','name':'ليل'}]");
        Prefs prefs;
        {
            Looks looks(&prefs);
            QVERIFY(looks.current().isEmpty() && looks.mine().isEmpty());
            QSignalSpy changed(&looks, &Looks::changed);
            looks.setCurrent(current);
            looks.setMine(mine);
            QCOMPARE(changed.size(), 2);
        }
        const Looks again(&prefs);
        QCOMPARE(again.current(), current);
        QCOMPARE(again.mine(), mine);
    }
    void readsAgainAfterAnImport() {
        Prefs prefs;
        Looks looks(&prefs);
        looks.setMode(QStringLiteral("dark"));
        set("theme/mode", "light");
        set("theme/current", q("{'base':'orbite'}"));
        set("theme/mine", q("[{'base':'ligne'}]"));
        QSignalSpy changed(&looks, &Looks::changed), dark(&looks, &Looks::darkChanged);
        looks.reload();
        QCOMPARE(changed.size(), 1);
        QCOMPARE(dark.size(), 1);
        QCOMPARE(looks.mode(), QStringLiteral("light"));
        QVERIFY(!looks.dark());
        QCOMPARE(looks.current(), q("{'base':'orbite'}"));
        QCOMPARE(looks.mine(), q("[{'base':'ligne'}]"));
    }
    // A backup made by a Lumo from before the themes, brought into this one.
    void importsAnOlderBackup() {
        {
            QSettings old(file("old.ini").toLocalFile(), QSettings::IniFormat);
            old.setValue(QStringLiteral("look/theme"), QStringLiteral("starfall"));
            old.setValue(QStringLiteral("look/accent"), QStringLiteral("wallpaper"));
        }
        Prefs prefs;
        Looks looks(&prefs);
        connect(&prefs, &Prefs::imported, &looks, &Looks::reload);
        QVERIFY(prefs.importSettings(file("old.ini")));
        const QJsonObject look = object(looks.current());
        QCOMPARE(look.value(QLatin1String("base")).toString(), QStringLiteral("starfall"));
        QCOMPARE(look.value(QLatin1String("shared")).toObject().value(QLatin1String("accentSource")).toString(), QStringLiteral("wallpaper"));
    }

    void savesAndOpensAFile() {
        Prefs prefs;
        const Looks looks(&prefs);
        const QString text = q("{'base':'zellige','name':'Fès ليل'}");
        QVERIFY(looks.save(file("a.lumotheme"), text));
        QCOMPARE(looks.open(file("a.lumotheme")), text);
        QVERIFY(looks.save(file("a.lumotheme"), QStringLiteral("{}")));   // over it
        QCOMPARE(looks.open(file("a.lumotheme")), QStringLiteral("{}"));

        const QString most(64 * 1024, QLatin1Char('a'));
        QVERIFY(looks.save(file("most"), most));
        QCOMPARE(looks.open(file("most")), most);
        QVERIFY(looks.save(file("more"), most + QLatin1Char('a')));
        QCOMPARE(looks.open(file("more")), QString());

        QCOMPARE(looks.open(file("missing")), QString());
        QVERIFY(!looks.save(file("no/such/folder"), text));
    }

    // ------------------------------------------------------------ Themes.js

    void presetsResolve_data() { presetRows(); }
    void presetsResolve() {
        QFETCH(QString, id);
        QFETCH(bool, dark);
        const QString look = QStringLiteral("{ base: '%1' }").arg(id), v = dark ? QStringLiteral("true") : QStringLiteral("false");
        const QString spec = QStringLiteral("resolve(%1, %2)").arg(look, v);
        QCOMPARE(js(QStringLiteral("look(%1).base").arg(look)), QStringLiteral("\"%1\"").arg(id));
        QCOMPARE(js(spec + QStringLiteral(".dark")), v);
        // Every choice is there and is a good one: checking them leaves nothing out…
        QCOMPARE(js(QStringLiteral("Object.keys(defaults).filter(function (k) { return k !== 'dark' && !same(clean(%1)[k], %1[k]) })").arg(spec)), QStringLiteral("[]"));
        // …and nothing is there that isn't a choice.
        QCOMPARE(js(QStringLiteral("Object.keys(%1).filter(function (k) { return defaults[k] === undefined })").arg(spec)), QStringLiteral("[]"));
        // The dark version is the darker one.
        QCOMPARE(js(QStringLiteral("luminance(%1.bg) < luminance(%1.text)").arg(spec)), v);
        // Its fonts are among those Lumo brings.
        QCOMPARE(js(QStringLiteral("['font', 'headFont', 'mono'].filter(function (k) { return fonts.indexOf(%1[k]) < 0 })").arg(spec)), QStringLiteral("[]"));
    }
    void presetsRead_data() { presetRows(); }
    void presetsRead() {
        QFETCH(QString, id);
        QFETCH(bool, dark);
        const QString v = dark ? QStringLiteral("true") : QStringLiteral("false");
        QCOMPARE(js(QStringLiteral("failing({ base: '%1' }, %2)").arg(id, v)), QStringLiteral("[]"));
        // Its colorways too.
        QCOMPARE(js(QStringLiteral("preset('%1').ways.map(function (w) { return [w.id, failing({ base: '%1', dark: w.dark, light: w.light }, %2)] })"
                                   ".filter(function (w) { return w[1].length > 0 })").arg(id, v)), QStringLiteral("[]"));
    }
    void fontsAreBundled() {
        const QStringList files = QDir(QStringLiteral(LUMO_SOURCE_DIR "/qml/fonts")).entryList({QStringLiteral("*.ttf")});
        for (const QJsonValue &font : QJsonDocument::fromJson(js("fonts.filter(function (f) { return f })").toUtf8()).array()) {
            const QString name = font.toString().remove(QLatin1Char(' '));
            QVERIFY2(!files.filter(name + QLatin1Char('-')).isEmpty(), qPrintable(name));
        }
    }

    void cleans_data() {
        QTest::addColumn<QString>("in");
        QTest::addColumn<QString>("out");
        const auto row = [](const char *name, const char *in, const char *out) { QTest::newRow(name) << QString::fromUtf8(in) << QString::fromUtf8(out); };
        row("nothing", "undefined", "{}");
        row("null", "null", "{}");
        row("unknown", "{ evil: 1, dark: false, ways: [], id: 'x' }", "{}");
        row("colors", "{ bg: '#123456', card: '#80FFFFFF', text: '#abcdef' }", "{'bg':'#123456','card':'#80FFFFFF','text':'#abcdef'}");
        row("bad colors", "{ bg: 'red', bg2: '#12', card: '#12345G', line: '#1234567', text: 7, dim: null, accent: '#123456; x', good: {} }", "{}");
        row("choices", "{ frame: 'mosaic', nav: 'dock', motion: 'still' }", "{'frame':'mosaic','nav':'dock','motion':'still'}");
        row("bad choices", "{ frame: 'blob', nav: 3, buttons: null, level: ['bar'], pattern: '' }", "{}");
        row("too much", "{ radius: 900, opacity: 7, textScale: 99, islandWidth: 1e9 }", "{'radius':28,'opacity':1,'textScale':1.3,'islandWidth':700}");
        row("too little", "{ radius: -4, opacity: 0, textScale: 0, gap: 0, pillHeight: 1 }", "{'radius':0,'opacity':0.4,'textScale':0.85,'gap':2,'pillHeight':34}");
        row("not numbers", "{ radius: '12', opacity: NaN, border: Infinity, gap: true }", "{}");
        row("switches", "{ toned: true, seeThrough: 'yes' }", "{'toned':true}");
        row("tones", "{ tones: ['#111111', '#222222', '#333333', '#444444', '#555555', '#666666'] }", "{'tones':['#111111','#222222','#333333','#444444','#555555']}");
        row("bad tones", "{ tones: ['#111111', 'red', '#333333', '#444444', '#555555'] }", "{}");
        row("tones that aren't", "{ tones: 5 }", "{}");
        row("fonts", "{ font: '<b>In\"ter</b>', headFont: '', mono: 4 }", "{'font':'bInter/b','headFont':''}");
        row("Lumo's color", "{ lumoColor: '' }", "{'lumoColor':''}");
        row("bad Lumo's color", "{ lumoColor: 'blue' }", "{}");
        // names every JavaScript object already has
        row("built-in names", "JSON.parse('{\"constructor\": \"x\", \"toString\": 1, \"__proto__\": 2}')", "{}");
    }
    void cleans() {
        QFETCH(QString, in);
        QFETCH(QString, out);
        const QString got = js(QStringLiteral("clean(%1)").arg(in));
        QVERIFY2(!got.startsWith(QLatin1String("error")), qPrintable(got));
        QCOMPARE(object(got), object(q(out.toUtf8())));
    }
    void looksAreChecked() {
        // An unknown theme is the first; a choice in the wrong half is left out.
        QCOMPARE(object(js("look({ base: 'nope', name: '<i>A</i>', more: 1, shared: { bg: '#123456', radius: 3 }, dark: { radius: 5, bg: '#123456' } })")),
                 object(q("{'base':'classic','name':'iA/i','shared':{'radius':3},'dark':{'bg':'#123456'},'light':{}}")));
        QCOMPARE(js("look({ name: new Array(100).join('a') }).name.length"), QStringLiteral("40"));
        for (const char *odd : {"undefined", "null", "{}", "[]", "'text'", "{ shared: 3, dark: 'x', light: null, name: 5 }"})
            QCOMPARE(object(js(QStringLiteral("look(%1)").arg(QLatin1String(odd)))), object(q("{'base':'classic','name':'','shared':{},'dark':{},'light':{}}")));
    }

    void changes() {
        m_js.evaluate(QStringLiteral("var one = change({ base: 'zellige' }, { radius: 9, bg: '#010203' }, true)"));
        QCOMPARE(object(js("one")), object(q("{'base':'zellige','name':'','shared':{'radius':9},'dark':{'bg':'#010203'},'light':{}}")));
        QCOMPARE(js("changed(one)"), QStringLiteral("2"));
        QCOMPARE(js("resolve(one, true).bg"), QStringLiteral("\"#010203\""));
        QCOMPARE(js("resolve(one, false).bg"), js("resolve({ base: 'zellige' }, false).bg"));
        QCOMPARE(js("resolve(one, false).radius"), QStringLiteral("9"));
        // The theme's own values again: nothing is kept.
        QCOMPARE(js("changed(change(one, { radius: preset('zellige').spec.radius, bg: preset('zellige').dark.bg }, true))"), QStringLiteral("0"));
        QCOMPARE(js("changed(change({ base: 'zellige' }, resolve({ base: 'zellige' }, false), false))"), QStringLiteral("0"));
        // The other version's color isn't its own.
        QCOMPARE(js("changed(change(one, { bg: preset('zellige').dark.bg }, false))"), QStringLiteral("3"));
        // What was given is left as it was.
        QCOMPARE(js("changed(one)"), QStringLiteral("2"));
    }

    void takesParts() {
        // Every part of every theme, put on two others, is recognized as looking like it.
        QCOMPARE(js("(function () { var bad = []; [preset('classic'), preset('zellige')].forEach(function (a) { presets.forEach(function (b) { parts.forEach(function (p) {"
                    " var l = take({ base: a.id }, p.id, { base: b.id }), from = sourceOf(l, p.id), i = { base: from };"
                    " var ok = from !== '' && [true, false].every(function (d) { var x = resolve(i, d), y = resolve({ base: b.id }, d), z = resolve(l, d);"
                    "   return p.keys.every(function (k) { return same(x[k], y[k]) && same(z[k], y[k]) }) });"
                    " var rest = parts.every(function (q) { return q.id === p.id || sourceOf(l, q.id) === sourceOf({ base: a.id }, q.id) });"
                    " if (!ok || !rest) bad.push(a.id + ' + ' + p.id + ' of ' + b.id) }) }) }); return bad })()"), QStringLiteral("[]"));
        QCOMPARE(js("sourceOf(take({ base: 'classic' }, 'colors', { base: 'synthe' }), 'colors')"), QStringLiteral("\"synthe\""));
        QCOMPARE(js("sourceOf(change({ base: 'synthe' }, { bg: '#010203' }, true), 'colors')"), QStringLiteral("\"\""));
        QCOMPARE(js("changed(take(take({ base: 'classic' }, 'nav', { base: 'orbite' }), 'nav', { base: 'classic' }))"), QStringLiteral("0"));
    }

    void surprisesRead() {
        // From every theme, with nothing locked and with each part locked, a few times over.
        QCOMPARE(js("(function () { var bad = []; presets.forEach(function (p) { [''].concat(parts.map(function (x) { return x.id })).forEach(function (lock) {"
                    " for (var n = 0; n < 3; n++) { var l = surprise({ base: p.id }, lock ? [lock] : []);"
                    "  if (!same(l, look(l))) bad.push(p.id + ': not a clean look');"
                    "  if (lock && !parts.filter(function (x) { return x.id === lock })[0].keys.every(function (k) {"
                    "     return [true, false].every(function (d) { return same(resolve(l, d)[k], resolve({ base: p.id }, d)[k]) }) })) bad.push(p.id + ': ' + lock + ' was locked');"
                    "  [true, false].forEach(function (d) { failing(l, d).forEach(function (f) { bad.push(p.id + (d ? ' dark' : ' light') + ' lock ' + lock + ': ' + f) }) }) } }) });"
                    " return bad.slice(0, 20) })()"), QStringLiteral("[]"));
    }
    void palettesRead() {
        QCOMPARE(js("(function () { var bad = []; ['#000000', '#FFFFFF', '#808080'].concat(Array.from({ length: 72 }, function (_, i) { return hsl(i * 5, 0.8, 0.5) }))"
                    ".forEach(function (seed) { [true, false].forEach(function (d) { var p = paletteFrom(seed, d); if (!same(clean(p), p)) bad.push(seed + ' not clean');"
                    " var l = change({ base: 'zellige' }, p, d); failing(l, d).forEach(function (f) { bad.push(seed + (d ? ' dark ' : ' light ') + f) }) }) }); return bad.slice(0, 20) })()"),
                 QStringLiteral("[]"));
    }
    void contrastIsFixed() {
        // Colors at random, most of them unreadable, read once fixed, as long as black or white
        // reads on both the background and the cards: otherwise no text color can.
        QCOMPARE(js("(function () { var bad = [], tried = 0, keys = ['bg', 'card', 'text', 'dim', 'accent', 'good', 'warn', 'bad', 'info'];"
                    " function any() { return hsl(Math.random() * 360, Math.random(), Math.random()) }"
                    " for (var n = 0; n < 400; n++) { var ch = { toned: n % 2 === 0, tones: [any(), any(), any(), any(), any()] }; keys.forEach(function (k) { ch[k] = any() });"
                    "  if (!['#000000', '#FFFFFF'].some(function (c) { return contrast(c, ch.bg) >= 4.5 && contrast(c, ch.card) >= 4.5 })) continue; tried++;"
                    "  var l = change({}, ch, true), f = failing(change(l, fixContrast(resolve(l, true)), true), true);"
                    "  if (f.length) bad.push('bg ' + ch.bg + ' card ' + ch.card + ': ' + f.join(', ')) }"
                    " return bad.length ? [bad.length + ' of ' + tried].concat(bad.slice(0, 5)) : [] })()"), QStringLiteral("[]"));
    }
};

QTEST_MAIN(TestLooks)
#include "test_looks.moc"
