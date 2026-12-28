#include "uincampus/bibliotheque/Ouvrage.hpp"

#include <algorithm>
#include <format>
#include <utility>
#include <chrono>

namespace uin::bibliotheque {

Ouvrage::Ouvrage(
Isbn isbn,
std::string titre,
std::vector<std::string> auteurs,
AnneePublication annee,
Cote cote)
: isbn_(std::move(isbn)),
titre_(std::move(titre)),
auteurs_(std::move(auteurs)),
annee_(annee),
cote_(std::move(cote)) {
if (titre_.empty()) {
throw ErreurBibliotheque("Le titre d'un ouvrage ne peut pas etre vide");
}
const bool auteurs_valides =
!auteurs_.empty() &&
std::ranges::all_of(auteurs_, [](const std::string& a) { return !a.empty(); });
if (!auteurs_valides) {
throw ErreurBibliotheque("Un ouvrage doit avoir au moins un auteur non vide");
}
if (!annee_.ok() || annee_ == std::chrono::year::min() ||
    annee_ < std::chrono::year{1450} || annee_ > std::chrono::year{2027}) {
    throw ErreurBibliotheque("Annee de publication invalide");
}
}

void Ouvrage::ajouter_exemplaire(Exemplaire exemplaire) {
if (exemplaire.isbn() != isbn_) {
throw ErreurBibliotheque(
std::format(
"L'exemplaire '{}' ne correspond pas a l'ISBN de l'ouvrage '{}'",
exemplaire.numero().valeur(),
isbn_.valeur()));
}
const bool existe_deja = std::ranges::any_of(
exemplaires_,
[&](const Exemplaire& ex) { return ex.numero() == exemplaire.numero(); });
if (existe_deja) {
throw ErreurBibliotheque(
std::format("Doublon de numero d'inventaire : '{}'", exemplaire.numero().valeur()));
}
exemplaires_.push_back(std::move(exemplaire));
}

std::optional<Exemplaire> Ouvrage::trouver_exemplaire(const NumeroInventaire& numero) const {
const auto it = std::ranges::find_if(
exemplaires_,
[&](const Exemplaire& ex) { return ex.numero() == numero; });
if (it == exemplaires_.end()) {
return std::nullopt;
}
return *it;
}

Exemplaire* Ouvrage::trouver_exemplaire_mutable(const NumeroInventaire& numero) noexcept {
const auto it = std::ranges::find_if(
exemplaires_,
[&](const Exemplaire& ex) { return ex.numero() == numero; });
if (it == exemplaires_.end()) {
return nullptr;
}
return &(*it);
}

std::size_t Ouvrage::nombre_exemplaires_disponibles() const noexcept {
return static_cast<std::size_t>(std::ranges::count_if(
exemplaires_,
[](const Exemplaire& ex) { return ex.est_disponible(); }));
}

} // namespace uin::bibliotheque
