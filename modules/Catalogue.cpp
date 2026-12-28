#include "uincampus/bibliotheque/Catalogue.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <ranges>
#include <string>
#include <utility>

namespace uin::bibliotheque {

namespace {

std::string en_minuscules(std::string_view texte) {
std::string resultat;
resultat.reserve(texte.size());
for (unsigned char c : texte) {
resultat.push_back(static_cast<char>(std::tolower(c)));
}
return resultat;
}

bool contient_sous_chaine_insensible_casse(std::string_view source, std::string_view motif) {
if (motif.empty()) {
return true;
}
const std::string source_min = en_minuscules(source);
const std::string motif_min = en_minuscules(motif);
return source_min.find(motif_min) != std::string::npos;
}

} // namespace

void Catalogue::ajouter_ouvrage(Ouvrage ouvrage) {
const bool existe_deja = std::ranges::any_of(
ouvrages_,
[&](const Ouvrage& o) { return o.isbn() == ouvrage.isbn(); });
if (existe_deja) {
throw ErreurBibliotheque(
std::format("Ouvrage deja present dans le catalogue (ISBN '{}')", ouvrage.isbn().valeur()));
}
ouvrages_.push_back(std::move(ouvrage));
}

std::optional<Ouvrage> Catalogue::trouver_par_isbn(const Isbn& isbn) const {
const auto it = std::ranges::find_if(
ouvrages_,
[&](const Ouvrage& o) { return o.isbn() == isbn; });
if (it == ouvrages_.end()) {
return std::nullopt;
}
return *it;
}

Ouvrage* Catalogue::trouver_par_isbn_mutable(const Isbn& isbn) noexcept {
const auto it = std::ranges::find_if(
ouvrages_,
[&](const Ouvrage& o) { return o.isbn() == isbn; });
if (it == ouvrages_.end()) {
return nullptr;
}
return &(*it);
}

std::vector<Ouvrage> Catalogue::rechercher_par_titre(std::string_view motif) const {
std::vector<Ouvrage> resultats;
auto vue = ouvrages_ | std::views::filter([&](const Ouvrage& o) {
return contient_sous_chaine_insensible_casse(o.titre(), motif);
});
std::ranges::copy(vue, std::back_inserter(resultats));
return resultats;
}

std::vector<Ouvrage> Catalogue::rechercher_par_auteur(std::string_view motif) const {
std::vector<Ouvrage> resultats;
auto vue = ouvrages_ | std::views::filter([&](const Ouvrage& o) {
return std::ranges::any_of(o.auteurs(), [&](const std::string& auteur) {
return contient_sous_chaine_insensible_casse(auteur, motif);
});
});
std::ranges::copy(vue, std::back_inserter(resultats));
return resultats;
}

std::vector<Ouvrage> Catalogue::rechercher_par_cote(const Cote& cote) const {
std::vector<Ouvrage> resultats;
auto vue = ouvrages_ | std::views::filter([&](const Ouvrage& o) {
return o.cote() == cote;
});
std::ranges::copy(vue, std::back_inserter(resultats));
return resultats;
}

} // namespace uin::bibliotheque