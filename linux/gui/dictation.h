#pragma once
#include <QtCore>
#include <cmath>
#include <functional>

namespace Dictation {
enum Risk { Normal, Unknown, Terminal, Ambiguous, Protected };
enum Policy { Warn, Timed, Pause };
enum Command { Enter, Newline, Send, Clear, Direct, Field, Literal, Ignore };

inline QStringList defaults() {
    return {"Enter | Return", "Zeilenumbruch", "Send Text", "Delete all", "direct input",
            "input field"};
}
inline QString phrase(QString text) {
    return text.simplified().toCaseFolded().remove(QRegularExpression("[.!?]+$")).trimmed();
}
// Five-entry settings predate the separate Enter key. Keep custom line-break
// phrases on Shift+Enter so they cannot unexpectedly submit a message.
inline QStringList commandSettings(QStringList values) {
    if (values.size() == Literal - 1) {
        QStringList breaks;
        for (const auto &alias : values.takeFirst().split('|')) {
            const auto key = phrase(alias);
            if (key != "enter" && key != "return")
                breaks << alias.trimmed();
        }
        values.prepend(breaks.isEmpty() ? defaults()[Newline] : breaks.join(" | "));
        values.prepend(defaults()[Enter]);
    }
    return values;
}
struct Commands {
    QHash<QString, Command> names;
    bool load(const QStringList &values) {
        QHash<QString, Command> result;
        if (values.size() != Literal)
            return false;
        for (int i = 0; i < values.size(); ++i) {
            for (const auto &alias : values[i].split('|')) {
                const auto key = phrase(alias);
                if (key.isEmpty() || result.contains(key))
                    return false;
                result.insert(key, Command(i));
            }
        }
        names = result;
        return true;
    }
    Command parse(const QString &text, bool draft = false) const {
        auto action = names.value(phrase(text), Literal);
        return action == Send && !draft ? Ignore : action;
    }
};

struct Rule {
    bool enabled = true;
    Policy policy = Timed;
    int seconds = 3;
    static Rule initial(Risk r) {
        return {r != Normal, r == Protected ? Pause : r == Ambiguous ? Warn : Timed, 3};
    }
    bool pause(Risk r) const { return r == Protected || (enabled && policy == Pause); }
};

// PCM16 mono, 24 kHz. Keep pre-roll locally and commit after a speech pause.
// Never send an empty buffer or split a sample.
struct Speech {
    QByteArray pending, pre;
    int frames = 0, quiet = 0;
    template <class Append, class Commit>
    void feed(QByteArray data, Append append, Commit commit,
              const std::function<void(float, bool)> &meter = {}) {
        pending += data;
        while (pending.size() >= 960) {
            auto frame = pending.left(960);
            pending.remove(0, 960);
            qint64 energy = 0;
            bool fullScale = false;
            for (int i = 0; i < 960; i += 2) {
                int sample = qFromLittleEndian<qint16>(frame.constData() + i);
                energy += sample * sample;
                fullScale |= sample == -32768 || sample == 32767;
            }
            // 20 ms RMS, mapped from -60 dBFS to -6 dBFS for the display only.
            if (meter)
                meter(qBound(0., (10 * std::log10(qMax(1., energy / 480.) /
                                                  (32768. * 32768.)) + 60) / 54, 1.),
                      fullScale);
            bool voice = energy > 480 * 240 * 240;
            if (!frames && !voice) {
                pre = (pre + frame).right(9600);
                continue;
            }
            if (!frames) {
                frame.prepend(pre);
                pre.clear();
            }
            append(frame);
            ++frames;
            quiet = voice ? 0 : quiet + 1;
            if (quiet >= 24 || frames >= 750) {
                commit();
                quiet = frames = 0;
            }
        }
    }
    template <class Append, class Commit> void finish(Append append, Commit commit) {
        if (frames) {
            pending.truncate(pending.size() & ~1);
            pending.append(QByteArray(qMax(0, 6 - frames) * 960, 0));
            if (!pending.isEmpty())
                append(pending);
            commit();
        }
        *this = {};
    }
};

// Acknowledgments identify the item for each commit. Completions can race
// acknowledgments and arrive out of order. Never replay a completed action.
struct Turns {
    int awaiting = 0;
    QQueue<QString> order;
    QSet<QString> seen;
    QHash<QString, QString> results;
    bool empty() const { return !awaiting && order.isEmpty(); }
    bool accept(const QJsonObject &event, QStringList &ready) {
        const auto type = event["type"].toString();
        const auto id = event["item_id"].toString();
        if (type == "error" || type.endsWith(".failed"))
            return false;
        if (type == "input_audio_buffer.committed") {
            if (id.isEmpty() || !awaiting || seen.contains(id))
                return false;
            --awaiting;
            order.enqueue(id);
            seen.insert(id);
        } else if (type == "conversation.item.input_audio_transcription.completed") {
            if (id.isEmpty() || !event["transcript"].isString())
                return false;
            if (seen.contains(id) && !order.contains(id))
                return true;
            if (!seen.contains(id) && !awaiting)
                return false;
            if (!results.contains(id))
                results.insert(id, event["transcript"].toString());
            if (results.size() > 32)
                return false;
        }
        while (!order.isEmpty() && results.contains(order.head()))
            ready.append(results.take(order.dequeue()));
        return true;
    }
};
} // namespace Dictation
