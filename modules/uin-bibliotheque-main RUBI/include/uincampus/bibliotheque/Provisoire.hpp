#pragma once
// TYPES PROVISOIRES : à remplacer par ceux des membres 1 et 2 (Ouvrage, Exemplaire, Emprunt).
#include <chrono>
#include <string>
#include <vector>

namespace uin::bibliotheque {

using Date = std::chrono::year_month_day;

enum class EtatExemplaire { Disponible, Emprunte, Perdu, EnReparation };

struct Ouvrage {
    std::string isbn, titre, auteurs, cote;
    int annee{};
};
struct Exemplaire {
    std::string inventaire, isbn;
    EtatExemplaire etat{EtatExemplaire::Disponible};
};
struct Emprunt {
    std::string matricule, inventaire;
    Date debut, echeance;
};
struct Bibliotheque {
    std::vector<Ouvrage> ouvrages;
    std::vector<Exemplaire> exemplaires;
    std::vector<Emprunt> emprunts;
};

}  // namespace uin::bibliotheque
