#include "uincampus/bibliotheque/Types.hpp"

#include <algorithm>
#include <cctype>
#include <format>

namespace uin::bibliotheque {

namespace {

std::string trim_copie(std::string_view texte) {
const auto est_espace = [](unsigned char c) { return std::isspace(c) != 0; };
const auto debut = std::ranges::find_if_not(texte, est_espace);
if (debut == texte.end()) {
return {};
}
const auto fin = std::ranges::find_if_not(
texte.rbegin(),
std::make_reverse_iterator(debut),
est_espace).base();
return std::string{debut, fin};
}

bool contient_espace_interne(std::string_view texte) {
return std::ranges::any_of(texte, [](unsigned char c) { return std::isspace(c) != 0; });
}

bool est_caractere_isbn_valide(unsigned char c) {
return (std::isdigit(c) != 0) || c == '-' || c == 'X' || c == 'x';
}

} // namespace

ErreurBibliotheque::ErreurBibliotheque(const std::string& message)
: std::runtime_error(message.empty() ? "Erreur metier dans le module bibliotheque" : message) {}

Isbn::Isbn(std::string valeur) : valeur_(trim_copie(valeur)) {
if (valeur_.size() < 10 || contient_espace_interne(valeur_) ||
!std::ranges::all_of(valeur_, [](unsigned char c) { return est_caractere_isbn_valide(c); })) {
throw ErreurBibliotheque(std::format("ISBN invalide : '{}'", valeur));
}
}

Cote::Cote(std::string valeur) : valeur_(trim_copie(valeur)) {
if (valeur_.empty()) {
throw ErreurBibliotheque("La cote d'un ouvrage ne peut pas etre vide");
}
}

NumeroInventaire::NumeroInventaire(std::string valeur) : valeur_(trim_copie(valeur)) {
if (valeur_.empty() || contient_espace_interne(valeur_)) {
throw ErreurBibliotheque(std::format("Numero d'inventaire invalide : '{}'", valeur));
}
}

} // namespace uin::bibliotheque