#pragma once
#include "addresses.h"
#include "shellsymbols.h"

namespace Dictation {
struct TurnFormat {
    bool needsSpace = false;
    bool endsWithAddress = false;

    // Keep only formatting state between turns. Never probe executable paths.
    bool cli = false;
    bool joinNext = false;
    bool canExtend = false;

    static bool commandStart(const QString &text) {
        static const QSet<QString> commands = {
            "cd", "pwd", "ls", "cp", "mv", "rm", "mkdir", "rmdir", "touch", "cat", "less",
            "head", "tail", "find", "grep", "rg", "sed", "awk", "sort", "diff", "ln", "chmod",
            "chown", "tar", "rsync", "scp", "ssh", "curl", "wget", "sudo", "env", "echo",
            "printf", "bash", "sh", "zsh", "git", "gh", "make", "cmake", "cargo", "rustc",
            "python", "python3", "pip", "pip3", "node", "npm", "npx", "pnpm", "yarn", "go",
            "docker", "podman", "kubectl", "systemctl", "journalctl", "dnf", "rpm", "apt",
            "dpkg", "flatpak", "nano", "vim", "vi", "vikictl"};
        return commands.contains(text.section(QRegularExpression(R"(\s+)"), 0, 0).toLower());
    }

    QChar quote, lastOperator;
    QString shellText(const QString &text, bool firstCommand) {
        static const QRegularExpression token(
            R"cli("(?:\\.|[^"\\])*"|'[^']*'|\S+)cli");
        auto matches = token.globalMatch(text);
        QList<QRegularExpressionMatch> parts;
        while (matches.hasNext())
            parts.append(matches.next());
        QString out;
        qsizetype end = 0;
        for (qsizetype i = 0; i < parts.size(); ++i) {
            const auto gap = text.mid(end, parts[i].capturedStart() - end);
            auto word = parts[i].captured();
            QString symbol;
            // Do not turn a program name into an operator.
            if (!firstCommand) {
                QString phrase;
                qsizetype last = i;
                for (auto j = i; j < parts.size() && j < i + 4; ++j) {
                    if (j != i)
                        phrase += ' ';
                    phrase += parts[j].captured().toCaseFolded();
                    if (j + 1 == parts.size() && phrase.endsWith('.'))
                        phrase.chop(1);
                    const auto found = shellSymbols().constFind(phrase);
                    if (found != shellSymbols().cend()) {
                        symbol = found.value();
                        last = j;
                    }
                }
                i = last;
            }
            end = parts[i].capturedEnd();
            if (symbol == " ") {
                if (needsSpace)
                    out += ' ';
                needsSpace = joinNext = canExtend = false;
                lastOperator = {};
                continue;
            }
            const bool spoken = !symbol.isEmpty();
            bool opening = false, closing = false;
            if (spoken) {
                word = symbol;
                if (word == "'" || word == "\"") {
                    closing = quote == word.front();
                    opening = quote.isNull();
                    if (opening || closing)
                        quote = opening ? word.front() : QChar();
                }
            }
            const bool option = (word == "-" || word == "--") && !joinNext;
            const bool operatorToken = spoken && QStringLiteral("<>|&").contains(word);
            const bool repeated = operatorToken && lastOperator == word.front();
            lastOperator = operatorToken ? word.front() : QChar();
            const bool attach = closing || repeated ||
                                (spoken && canExtend && !opening && !option && !operatorToken);
            if (needsSpace && !joinNext && !attach)
                out += gap.isEmpty() || spoken ? QStringLiteral(" ") : gap;
            out += word;
            needsSpace = true;
            joinNext = (spoken && !closing && !operatorToken && !QStringLiteral(")]}").contains(word)) ||
                       (end == text.size() &&
                        (word.endsWith('=') || word.endsWith('\\') || word.endsWith('/')));
            canExtend = !firstCommand && !word.startsWith('-') &&
                        word != "|" && word != ">" && word != "<" && word != "&&";
            firstCommand = false;
        }
        return out;
    }

    // Outside terminals, protect turns with visible shell syntax without
    // consulting PATH or executing anything from the transcript.
    static bool shellSyntax(const QString &text) {
        static const QRegularExpression syntax(
            R"((?:^|\h)(?:--?[a-zA-Z0-9]|(?:[~.]|\.\.)?/\S|[a-zA-Z_][a-zA-Z0-9_]*=|['"]))"
            R"(|\$[a-zA-Z_{(]|\||&&|(?:^|\h)\d*[<>]|\h\.{1,2}$)");
        return syntax.match(text).hasMatch();
    }

    QString next(const QString &raw, bool terminal = false) {
        static const QRegularExpression padding(R"(^\h+|\h+$)");
        auto text = raw;
        text.remove(padding);
        if (text.isEmpty())
            return {};
        // A terminal is also used for prose. Its role alone is not a command.
        const auto control = text.toCaseFolded().simplified().remove(QRegularExpression("[.!?]+$"));
        if (cli && (control == "end shell" || control == "shell ende" ||
                    control == "fin du shell" || control == "fin de shell")) {
            *this = {};
            return {};
        }
        if (!cli && (control == "shell mode" || control == "shell modus" ||
                     control == "mode shell" || control == "modo shell")) {
            *this = {};
            cli = true;
            return {};
        }
        static const QRegularExpression prefix(
            R"(^shell(\h*[:,.]\h*|\h+)([a-z0-9_+./~-]+)(?=\h|$))",
            QRegularExpression::CaseInsensitiveOption);
        bool firstCommand = false;
        if (!cli && !text.contains('\n') && !text.contains('\r')) {
            const auto m = prefix.match(text);
            if (m.hasMatch() && (m.captured(1).contains(':') ||
                                 commandStart(m.captured(2)) ||
                                 (m.capturedEnd() == text.size() && m.capturedLength(2) > 1))) {
                text.remove(0, m.capturedStart(2));
                if (!text.contains(' ') && text.endsWith('.') && text.size() > 1)
                    text.chop(1);
                firstCommand = true;
            } else {
                // Ordinary sentences can also start with a program name.
                static const QRegularExpression spaces(R"(\s+)");
                const auto name = text.section(spaces, 0, 0);
                const auto second = text.section(spaces, 1, 1).toCaseFolded();
                firstCommand = commandStart(name) &&
                               (terminal || name == text || name == name.toLower() ||
                                shellSyntax(text) || shellSymbols().contains(second));
            }
            cli = firstCommand;
        }
        if (cli)
            return shellText(text, firstCommand);
        const bool syntax = shellSyntax(text.endsWith(" .") ? text.chopped(2) : text);
        const bool literal = terminal || syntax;
        // The recognizer can emit sentence punctuation in the following turn.
        if (endsWithAddress && text.startsWith('.') && (text.size() == 1 || text[1].isSpace())) {
            text.remove(0, 1);
            if (text.isEmpty())
                return {};
        }
        endsWithAddress = false;
        if (!syntax)
            text = formatAddresses(text, &endsWithAddress);
        // Defer the separator so standalone addresses have no trailing space.
        if (needsSpace && !text.front().isSpace() &&
            !QStringLiteral(".,;:!?)]}").contains(text.front()))
            text.prepend(' ');
        if (!literal)
            text = spacePunctuation(text);
        needsSpace = !text.back().isSpace();
        return text;
    }
};
} // namespace Dictation
