#pragma once
#include <QtCore>

namespace Dictation {
// Spoken vocabulary is independent of the interface locale. Prefer the
// longest phrase so "double quote" and "quote" stay distinct.
inline const QHash<QString, QString> &shellSymbols() {
    static const auto symbols = [] {
        QHash<QString, QString> result;
        auto add = [&](QString symbol, QString aliases) {
            for (const auto &alias : aliases.split('|'))
                result.insert(alias, symbol);
        };
        add(" ", "space|leerzeichen|espace|espacio");
        add("<", "kleiner|kleiner als|kleinerzeichen|less than|inférieur à|menor que");
        add(">", "größer|größer als|größerzeichen|greater than|supérieur à|mayor que");
        add(",", "komma|comma|virgule|coma");
        add(".", "punkt|dot|period|point|punto");
        add("-", "minus|bindestrich|dash|hyphen|tiret|moins|guion|guión|menos");
        add("--", "doppelminus|doppelstrich|double dash|double hyphen|double tiret|doble guion");
        add("_", "unterstrich|underscore|tiret du bas|guion bajo|guión bajo");
        add(":", "doppelpunkt|colon|deux points|dos puntos");
        add("|", "pipe|senkrechter strich|vertical bar|barre verticale|barra vertical");
        add("/", "slash|schrägstrich|forward slash|barre oblique|barra");
        add("\\", "backslash|back slash|rückstrich|umgekehrter schrägstrich|barre oblique inverse|barra inversa");
        add("(", "klammer auf|runde klammer auf|open parenthesis|left parenthesis|open paren|parenthèse ouvrante|abre paréntesis");
        add(")", "klammer zu|runde klammer zu|close parenthesis|right parenthesis|close paren|parenthèse fermante|cierra paréntesis");
        add("{", "geschweifte klammer auf|open brace|left brace|open curly bracket|accolade ouvrante|abre llave");
        add("}", "geschweifte klammer zu|close brace|right brace|close curly bracket|accolade fermante|cierra llave");
        add("[", "eckige klammer auf|open bracket|left bracket|open square bracket|crochet ouvrant|abre corchete");
        add("]", "eckige klammer zu|close bracket|right bracket|close square bracket|crochet fermant|cierra corchete");
        add("~", "tilde");
        add("#", "raute|doppelkreuz|hash|hashtag|pound sign|dièse|almohadilla");
        add("'", "apostroph|hochkomma|einfaches anführungszeichen|single quote|apostrophe|comilla simple");
        add("\"", "anführungszeichen|doppelhochkomma|doppeltes anführungszeichen|double quote|quote|guillemet|comillas dobles");
        add("$", "dollar|dollarzeichen|dollar sign|dólar");
        add("&", "kaufmännisches und|und zeichen|undzeichen|ampersand|esperluette");
        add("^", "zirkumflex|hochzeichen|dach|caret|circumflex|accent circonflexe|acento circunflejo");
        add("=", "gleich|gleichheitszeichen|equals|equal sign|égal|igual");
        return result;
    }();
    return symbols;
}
} // namespace Dictation
