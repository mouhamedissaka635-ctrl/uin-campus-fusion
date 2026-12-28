#pragma once
// Saisie robuste au clavier : une entrée invalide est redemandée avec explication ;
// la fin de l'entrée (Ctrl+D sous Linux, Ctrl+Z puis Entrée sous Windows) lève EntreeInterrompue.
#include <charconv>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

namespace uin::bibliotheque {

/// Levée quand l'entrée standard est fermée pendant une saisie (code de retour 2).
class EntreeInterrompue : public std::runtime_error {
public:
    EntreeInterrompue() : std::runtime_error("saisie interrompue (fin de l'entrée)") {}
};

/// Lit une ligne après avoir affiché `invite`.
/// @throws EntreeInterrompue si l'entrée est fermée.
inline std::string lire_ligne(std::istream& in, std::ostream& out, const std::string& invite) {
    out << invite << " : " << std::flush;
    std::string s;
    if (!std::getline(in, s)) throw EntreeInterrompue();
    if (!s.empty() && s.back() == '\r') s.pop_back();
    return s;
}

/// Lit une ligne non vide ; redemande tant qu'elle est vide.
inline std::string lire_texte(std::istream& in, std::ostream& out, const std::string& invite) {
    while (true) {
        auto s = lire_ligne(in, out, invite);
        if (!s.empty()) return s;
        out << "  Saisie vide : veuillez entrer une valeur.\n";
    }
}

/// Lit un entier dans [min, max] ; redemande avec explication tant que la saisie est invalide.
inline int lire_entier(std::istream& in, std::ostream& out, const std::string& invite, int min, int max) {
    while (true) {
        const auto s = lire_ligne(in, out, invite);
        int v{};
        const auto [fin, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
        if (s.empty() || ec != std::errc{} || fin != s.data() + s.size())
            out << "  '" << s << "' n'est pas un nombre entier.\n";
        else if (v < min || v > max)
            out << "  Le nombre doit être entre " << min << " et " << max << ".\n";
        else
            return v;
    }
}

}  // namespace uin::bibliotheque
