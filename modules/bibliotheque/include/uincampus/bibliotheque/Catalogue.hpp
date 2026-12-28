#pragma once

#include "uincampus/bibliotheque/Ouvrage.hpp"
#include "uincampus/bibliotheque/Types.hpp"

#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace uin::bibliotheque {

/// @brief Agrege l'ensemble des ouvrages de la bibliotheque et fournit les recherches.
/// @details Invariant : aucun doublon d'ISBN dans la collection d'ouvrages.
class Catalogue {
public:
Catalogue() = default;

void ajouter_ouvrage(Ouvrage ouvrage);

[[nodiscard]] std::optional<Ouvrage> trouver_par_isbn(const Isbn& isbn) const;
[[nodiscard]] Ouvrage* trouver_par_isbn_mutable(const Isbn& isbn) noexcept;

[[nodiscard]] std::vector<Ouvrage> rechercher_par_titre(std::string_view motif) const;
[[nodiscard]] std::vector<Ouvrage> rechercher_par_auteur(std::string_view motif) const;
[[nodiscard]] std::vector<Ouvrage> rechercher_par_cote(const Cote& cote) const;

[[nodiscard]] std::span<const Ouvrage> ouvrages() const noexcept { return ouvrages_; }
[[nodiscard]] std::size_t taille() const noexcept { return ouvrages_.size(); }

private:
std::vector<Ouvrage> ouvrages_;
};

} // namespace uin::bibliotheque