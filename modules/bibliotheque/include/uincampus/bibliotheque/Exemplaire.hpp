#pragma once

#include "uincampus/bibliotheque/Types.hpp"

#include <chrono>
#include <format>
#include <optional>
#include <string>
#include <variant>

namespace uin::bibliotheque {

/// @brief Etat "Disponible" : l'exemplaire peut etre emprunte ou reserve.
struct EtatDisponible {};

/// @brief Etat "Emprunte" : l'exemplaire est actuellement sorti par un usager.
/// @details Invariant : matriculeEmprunteur non vide et dateRetour >= dateEmprunt.
struct EtatEmprunte {
std::string matricule_emprunteur;
std::chrono::year_month_day date_emprunt;
std::chrono::year_month_day date_retour_prevue;

[[nodiscard]] auto operator<=>(const EtatEmprunte&) const noexcept = default;
};

/// @brief Etat "Reserve" : l'exemplaire est mis de cote pour un demandeur.
/// @details Invariant : identifiantDemandeur non vide.
struct EtatReserve {
std::string identifiant_demandeur;

[[nodiscard]] auto operator<=>(const EtatReserve&) const noexcept = default;
};

/// @brief Etat "Perdu" : l'exemplaire n'est plus disponible en collection active.
struct EtatPerdu {
std::string motif;
};

/// @brief Etat "EnReparation" : l'exemplaire est immobilise pour remise en etat.
struct EtatEnReparation {
std::string motif;
};

using EtatExemplaire = std::variant<
EtatDisponible,
EtatEmprunte,
EtatReserve,
EtatPerdu,
EtatEnReparation>;

/// @brief Represente un exemplaire physique d'un ouvrage identifie par son ISBN.
/// @details Invariant : numero et isbn sont valides ; l'etat porte des donnees coherentes.
class Exemplaire {
public:
Exemplaire(NumeroInventaire numero, Isbn isbn, EtatExemplaire etat = EtatDisponible{});

[[nodiscard]] const NumeroInventaire& numero() const noexcept { return numero_; }
[[nodiscard]] const Isbn& isbn() const noexcept { return isbn_; }
[[nodiscard]] const EtatExemplaire& etat() const noexcept { return etat_; }
[[nodiscard]] bool est_disponible() const noexcept;

void marquer_emprunte(
std::string matricule_emprunteur,
std::chrono::year_month_day date_emprunt,
std::chrono::year_month_day date_retour_prevue);

void marquer_disponible();
void marquer_reserve(std::string identifiant_demandeur);
void marquer_en_reparation(std::string motif);
void marquer_perdu(std::string motif);

private:
static void verifier_etat(const EtatExemplaire& etat);

NumeroInventaire numero_;
Isbn isbn_;
EtatExemplaire etat_;
};

} // namespace uin::bibliotheque

template <>
struct std::formatter<uin::bibliotheque::EtatExemplaire> : std::formatter<std::string> {
auto format(const uin::bibliotheque::EtatExemplaire& etat, std::format_context& ctx) const;
};