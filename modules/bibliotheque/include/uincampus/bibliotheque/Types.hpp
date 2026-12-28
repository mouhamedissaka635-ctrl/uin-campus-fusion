#pragma once

#include <chrono>
#include <compare>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>

namespace uin::bibliotheque {

/// @brief Exception metier levee lorsqu'une valeur ou regle du domaine bibliotheque est violee.
/// @details Invariant : porte toujours un message d'erreur non vide explicatif.
class ErreurBibliotheque : public std::runtime_error {
public:
explicit ErreurBibliotheque(const std::string& message);
};

/// @brief Objet valeur representant un identifiant ISBN normalise (10 ou 13 chiffres/tirets).
/// @details Invariant : contient au moins 10 caracteres non vides sans espaces internes.
class Isbn {
public:
explicit Isbn(std::string valeur);

[[nodiscard]] const std::string& valeur() const noexcept { return valeur_; }
[[nodiscard]] auto operator<=>(const Isbn&) const noexcept = default;

private:
std::string valeur_;
};

/// @brief Objet valeur representant la cote de classement d'un ouvrage en rayon.
/// @details Invariant : chaine non vide (apres suppression des espaces exterieurs).
class Cote {
public:
explicit Cote(std::string valeur);

[[nodiscard]] const std::string& valeur() const noexcept { return valeur_; }
[[nodiscard]] auto operator<=>(const Cote&) const noexcept = default;

private:
std::string valeur_;
};

/// @brief Objet valeur identifiant de maniere unique un exemplaire physique.
/// @details Invariant : chaine non vide representant le numero d'inventaire.
class NumeroInventaire {
public:
explicit NumeroInventaire(std::string valeur);

[[nodiscard]] const std::string& valeur() const noexcept { return valeur_; }
[[nodiscard]] auto operator<=>(const NumeroInventaire&) const noexcept = default;

private:
std::string valeur_;
};

using AnneePublication = std::chrono::year;

} // namespace uin::bibliotheque

template <>
struct std::formatter<uin::bibliotheque::Isbn> : std::formatter<std::string_view> {
auto format(const uin::bibliotheque::Isbn& isbn, std::format_context& ctx) const {
return std::formatter<std::string_view>::format(isbn.valeur(), ctx);
}
};

template <>
struct std::formatter<uin::bibliotheque::Cote> : std::formatter<std::string_view> {
auto format(const uin::bibliotheque::Cote& cote, std::format_context& ctx) const {
return std::formatter<std::string_view>::format(cote.valeur(), ctx);
}
};

template <>
struct std::formatter<uin::bibliotheque::NumeroInventaire> : std::formatter<std::string_view> {
auto format(const uin::bibliotheque::NumeroInventaire& num, std::format_context& ctx) const {
return std::formatter<std::string_view>::format(num.valeur(), ctx);
}
};