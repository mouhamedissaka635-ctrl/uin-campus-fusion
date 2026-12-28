#pragma once

#include "uincampus/bibliotheque/Exemplaire.hpp"
#include "uincampus/bibliotheque/Types.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace uin::bibliotheque {

/// @brief Represente une notice d'ouvrage et ses exemplaires physiques.
/// @details Invariant : titre non vide, au moins un auteur non vide, annee valide,
/// et chaque exemplaire porte le meme ISBN que l'ouvrage avec un numero unique.
class Ouvrage {
public:
Ouvrage(
Isbn isbn,
std::string titre,
std::vector<std::string> auteurs,
AnneePublication annee,
Cote cote);

[[nodiscard]] const Isbn& isbn() const noexcept { return isbn_; }
[[nodiscard]] const std::string& titre() const noexcept { return titre_; }
[[nodiscard]] const std::vector<std::string>& auteurs() const noexcept { return auteurs_; }
[[nodiscard]] AnneePublication annee() const noexcept { return annee_; }
[[nodiscard]] const Cote& cote() const noexcept { return cote_; }
[[nodiscard]] const std::vector<Exemplaire>& exemplaires() const noexcept { return exemplaires_; }

void ajouter_exemplaire(Exemplaire exemplaire);
[[nodiscard]] std::optional<Exemplaire> trouver_exemplaire(const NumeroInventaire& numero) const;
[[nodiscard]] Exemplaire* trouver_exemplaire_mutable(const NumeroInventaire& numero) noexcept;
[[nodiscard]] std::size_t nombre_exemplaires_disponibles() const noexcept;

private:
Isbn isbn_;
std::string titre_;
std::vector<std::string> auteurs_;
AnneePublication annee_;
Cote cote_;
std::vector<Exemplaire> exemplaires_;
};

} // namespace uin::bibliotheque