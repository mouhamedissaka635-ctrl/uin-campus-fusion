#include "uincampus/bibliotheque/Exemplaire.hpp"

#include <format>
#include <utility>

namespace uin::bibliotheque {

namespace {

template <class... Ts>
struct VisiteurOverload : Ts... {
using Ts::operator()...;
};

} // namespace

Exemplaire::Exemplaire(NumeroInventaire numero, Isbn isbn, EtatExemplaire etat)
: numero_(std::move(numero)), isbn_(std::move(isbn)), etat_(std::move(etat)) {
verifier_etat(etat_);
}

void Exemplaire::verifier_etat(const EtatExemplaire& etat) {
std::visit(
VisiteurOverload{
[](const EtatDisponible&) {},
[](const EtatEmprunte& e) {
if (e.matricule_emprunteur.empty()) {
throw ErreurBibliotheque("Matricule emprunteur vide pour un exemplaire emprunte");
}
if (!e.date_emprunt.ok() || !e.date_retour_prevue.ok()) {
throw ErreurBibliotheque("Dates d'emprunt invalides pour un exemplaire emprunte");
}
if (std::chrono::sys_days{e.date_retour_prevue} < std::chrono::sys_days{e.date_emprunt}) {
throw ErreurBibliotheque("Date de retour prevue anterieure a la date d'emprunt");
}
},
[](const EtatReserve& r) {
if (r.identifiant_demandeur.empty()) {
throw ErreurBibliotheque("Identifiant demandeur vide pour un exemplaire reserve");
}
},
[](const EtatPerdu&) {},
[](const EtatEnReparation&) {},
},
etat);
}

bool Exemplaire::est_disponible() const noexcept {
return std::holds_alternative<EtatDisponible>(etat_);
}

void Exemplaire::marquer_emprunte(
std::string matricule_emprunteur,
std::chrono::year_month_day date_emprunt,
std::chrono::year_month_day date_retour_prevue) {
if (!est_disponible()) {
throw ErreurBibliotheque(
std::format("L'exemplaire '{}' n'est pas disponible pour un emprunt", numero_.valeur()));
}
EtatEmprunte nouvel_etat{
std::move(matricule_emprunteur),
date_emprunt,
date_retour_prevue};
verifier_etat(nouvel_etat);
etat_ = std::move(nouvel_etat);
}

void Exemplaire::marquer_disponible() {
etat_ = EtatDisponible{};
}

void Exemplaire::marquer_reserve(std::string identifiant_demandeur) {
if (!est_disponible()) {
throw ErreurBibliotheque(
std::format("L'exemplaire '{}' ne peut pas etre reserve dans son etat actuel", numero_.valeur()));
}
EtatReserve nouvel_etat{std::move(identifiant_demandeur)};
verifier_etat(nouvel_etat);
etat_ = std::move(nouvel_etat);
}

void Exemplaire::marquer_en_reparation(std::string motif) {
EtatEnReparation nouvel_etat{std::move(motif)};
verifier_etat(nouvel_etat);
etat_ = std::move(nouvel_etat);
}

void Exemplaire::marquer_perdu(std::string motif) {
EtatPerdu nouvel_etat{std::move(motif)};
verifier_etat(nouvel_etat);
etat_ = std::move(nouvel_etat);
}

} // namespace uin::bibliotheque

auto std::formatter<uin::bibliotheque::EtatExemplaire>::format(
const uin::bibliotheque::EtatExemplaire& etat,
std::format_context& ctx) const {
using namespace uin::bibliotheque;
std::string texte = std::visit(
VisiteurOverload{
[](const EtatDisponible&) -> std::string { return "Disponible"; },
[](const EtatEmprunte& e) -> std::string {
return std::format("Emprunte par {}", e.matricule_emprunteur);
},
[](const EtatReserve& r) -> std::string {
return std::format("Reserve pour {}", r.identifiant_demandeur);
},
[](const EtatPerdu& p) -> std::string {
return p.motif.empty() ? "Perdu" : std::format("Perdu ({})", p.motif);
},
[](const EtatEnReparation& rep) -> std::string {
return rep.motif.empty() ? "En reparation" : std::format("En reparation ({})", rep.motif);
},
},
etat);
return std::formatter<std::string>::format(texte, ctx);
}