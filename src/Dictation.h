#pragma once

#include <QAudioDevice>
#include <QAudioFormat>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <functional>
#include <vector>

#include "Speech.h"
#include "Vocabulary.h"

class QAudioSource;
class QIODevice;
class ActiveWindow;
class EvdevKey;
class HoldShortcut;
class KeyboardRemote;


// Flow dictation: hold the key, speak, let go — the words are pasted where
// you type. Two quick taps: hands-free until the next press.
class Dictation : public QObject {
    Q_OBJECT
    // Also on D-Bus (io.github.mobenlamine.lumo /Dictation), so any key or script can drive it.
    Q_CLASSINFO("D-Bus Interface", "io.github.mobenlamine.lumo.Dictation")
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    // idle | listening | handsfree | transcribing | done | error
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString message READ message NOTIFY stateChanged)
    Q_PROPERTY(QString lastText READ lastText NOTIFY stateChanged)
    Q_PROPERTY(QVariantList levels READ levels NOTIFY levelsChanged)
    Q_PROPERTY(int elapsed READ elapsed NOTIFY levelsChanged)
    // "evdev" (left Ctrl alone), "portal" (a desktop shortcut) or "none"
    Q_PROPERTY(QString keyMode READ keyMode NOTIFY keyChanged)
    Q_PROPERTY(QString keyLabel READ keyLabel NOTIFY keyChanged)
    Q_PROPERTY(QString keyProblem READ keyProblem NOTIFY keyChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(int wordsToday READ wordsToday NOTIFY historyChanged)
    Q_PROPERTY(int totalWords READ totalWords NOTIFY historyChanged)
    Q_PROPERTY(int wordsPerMinute READ wordsPerMinute NOTIFY historyChanged)
    // Days in a row with something dictated, ending today or yesterday.
    Q_PROPERTY(int streak READ streak NOTIFY historyChanged)
    // Minutes saved against typing at 40 words a minute.
    Q_PROPERTY(int minutesSaved READ minutesSaved NOTIFY historyChanged)
    // Where you dictate: [{ app, words }], most words first.
    Q_PROPERTY(QVariantList apps READ apps NOTIFY historyChanged)
    // An optional clean-up by Claude, through the `claude` CLI on your plan:
    // "said" (as said: off), "natural" or "polished". Per app if you like.
    Q_PROPERTY(QString style READ style WRITE setStyle NOTIFY styleChanged)
    Q_PROPERTY(QVariantMap appStyles READ appStyles NOTIFY styleChanged)
    Q_PROPERTY(Speech *speech READ speech CONSTANT)
    Q_PROPERTY(Vocabulary *vocabulary READ vocabulary CONSTANT)
    // Silence the computer's sound while listening, so only your voice is heard.
    Q_PROPERTY(bool muteOutput READ muteOutput WRITE setMuteOutput NOTIFY muteOutputChanged)
    // What you said so far, while you still speak (the end of it, when it's long).
    Q_PROPERTY(QString partial READ partial NOTIFY partialChanged)
    // What this recording is for: "paste", "edit" (the selected text) or "note".
    Q_PROPERTY(QString purpose READ purpose NOTIFY stateChanged)
    // Voice notes: [{text, at}], newest first.
    Q_PROPERTY(QVariantList notes READ notes NOTIFY notesChanged)
    // "" follows the system default input.
    Q_PROPERTY(QString microphoneId READ microphoneId WRITE setMicrophoneId NOTIFY microphoneChanged)

public:
    Dictation(ActiveWindow *window, QObject *parent = nullptr);
    ~Dictation() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool on);
    QString state() const { return m_state; }
    QString message() const { return m_message; }
    QString lastText() const { return m_lastText; }
    QVariantList levels() const { return m_levels; }
    int elapsed() const { return m_active ? int(m_clock.elapsed()) : 0; }
    QString keyMode() const { return m_keyMode; }
    QString keyLabel() const;
    QString keyProblem() const { return m_keyProblem; }
    QVariantList history() const { return m_history; }
    int wordsToday() const;
    int totalWords() const { return m_totalWords; }
    int wordsPerMinute() const;
    int streak() const;
    int minutesSaved() const;
    QVariantList apps() const;
    // The last `days` days, oldest first: [{ date, day, words }].
    Q_INVOKABLE QVariantList dailyWords(int days) const;
    QString style() const;
    void setStyle(const QString &style);
    QVariantMap appStyles() const;
    // "" puts the app back on the default style.
    Q_INVOKABLE void setAppStyle(const QString &app, const QString &style);
    Q_INVOKABLE QString styleFor(const QString &app) const;
    Speech *speech() const { return m_speech; }
    Vocabulary *vocabulary() const { return m_vocabulary; }
    bool muteOutput() const { return m_muteOutput; }
    void setMuteOutput(bool on);
    QString partial() const { return m_partial; }
    QString purpose() const { return m_purpose; }
    QVariantList notes() const { return m_notes; }
    // The language the "translate" style writes in, and the live preview.
    void setTranslateTo(const QString &language) { m_translateTo = language; }
    void setLivePreview(bool on) { m_live = on; }
    // Speak what to change in `selection`; the result is pasted over it.
    void editSelection(const QString &selection);
    Q_INVOKABLE void addNote(const QString &text);
    Q_INVOKABLE void removeNote(int index);

public slots:
    // Hands-free like toggle(), but the words are kept as a note.
    Q_SCRIPTABLE void note();
    Q_SCRIPTABLE void toggle(); // start hands-free, or finish
    Q_SCRIPTABLE void cancel();
    Q_SCRIPTABLE void pasteLast();

public:
    Q_INVOKABLE void copy(const QString &text);
    Q_INVOKABLE QVariantList microphones() const;
    QString microphoneId() const;
    void setMicrophoneId(const QString &id);
    Q_INVOKABLE void configureKey();
    Q_INVOKABLE void clearHistory();

signals:
    void enabledChanged();
    void stateChanged();
    void levelsChanged();
    void keyChanged();
    void historyChanged();
    void sound(const QString &name);
    void microphoneChanged();
    void muteOutputChanged();
    void styleChanged();
    void partialChanged();
    void notesChanged();

private:
    void listenTo();
    void setupKey();
    void silenceSpeakers();
    void restoreSpeakers();
    QAudioDevice microphone() const;
    void keyDown();
    void keyUp();
    bool startRecording();
    void stopRecording(bool keep);
    void readAudio();
    void onTranscribed(quint64 ticket, const QString &text, const QString &error);
    void paste(const QString &text);
    // The words are ready: keep them, count them, paste them.
    void finish(const QString &text);
    // Asks Claude to clean the words up in `style`, then finishes; as said if it can't.
    void polish(const QString &text, const QString &style);
    void applyEdit(const QString &instruction);
    // One question to Claude, no tools, on your plan: `then` gets "" if it can't.
    void askClaude(const QString &system, const QString &input, const std::function<void(const QString &)> &then);
    void setPartial(const QString &text);
    void saveNotes();
    void setState(const QString &s, const QString &message = {});
    void record(const QString &text, double seconds);
    void loadHistory();
    void saveHistory();

    ActiveWindow *m_window;
    Speech *m_speech;
    Vocabulary *m_vocabulary;
    EvdevKey *m_evdev = nullptr;
    HoldShortcut *m_shortcut = nullptr;
    KeyboardRemote *m_remote;

    bool m_enabled = true;
    QString m_state = QStringLiteral("idle"), m_message, m_lastText;
    QString m_keyMode = QStringLiteral("none"), m_keyProblem;

    QPointer<QAudioSource> m_source;
    QPointer<QIODevice> m_device;
    QAudioFormat m_format;
    std::vector<float> m_samples;
    double m_resamplePos = 0;
    float m_peak = 0;
    bool m_active = false, m_handsFree = false, m_heard = false;
    QElapsedTimer m_clock, m_keyDownAt, m_lastTap;
    QVariantList m_levels;
    QTimer m_levelTimer, m_doneTimer, m_maxTimer, m_armTimer, m_partialTimer;
    QString m_partial, m_purpose = QStringLiteral("paste"), m_selection, m_translateTo = QStringLiteral("English");
    QVariantList m_notes;
    bool m_live = true;
    quint64 m_partialTicket = 0;     // the preview being worked out, 0 for none
    QElapsedTimer m_partialClock;
    bool m_interrupted = false;
    bool m_muteOutput = true, m_outputMuted = false;
    quint64 m_ticket = 0;
    QString m_app;

    QVariantList m_history;
    QHash<QString, int> m_appWords;
    int m_totalWords = 0;
    double m_totalSeconds = 0;
};
