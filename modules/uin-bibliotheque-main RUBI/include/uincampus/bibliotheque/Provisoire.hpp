#pragma once
// TYPES PROVISOIRES : à remplacer par ceux des membres 1 et 2 (Ouvrage, Exemplaire, Emprunt).
#include <chrono>
#include <string>
#include <vector>

namespace uin::bibliotheque {

using Date = std::chrono::year_month_day;

enum class EtatExemplaire { Disponible, Emprunte, Perdu, EnReparation };

/// Ouvrage du catalogue (type provisoire). Rôle : décrire un titre.
/// Invariant : aucun contrôle ici ; l'unicité de l'ISBN est garantie par charger().
struct Ouvrage {
    std::string isbn, titre, auteurs, cote;
    int annee{};
};
/// Exemplaire physique d'un ouvrage (type provisoire).
/// Invariant : l'ISBN désigne un ouvrage existant et l'inventaire est unique (garanti par charger()).
struct Exemplaire {
    std::string inventaire, isbn;
    EtatExemplaire etat{EtatExemplaire::Disponible};
};
/// Emprunt en cours d'un exemplaire par un usager (type provisoire).
/// Invariant : l'échéance n'est pas antérieure au début (garanti par charger()).
struct Emprunt {
    std::string matricule, inventaire;
    Date debut, echeance;
};
/// Ensemble des données de la bibliothèque (type provisoire). Rôle : regrouper ouvrages, exemplaires et emprunts.
/// Invariant : références cohérentes entre les trois listes lorsqu'il vient de charger().
struct Bibliotheque {
    std::vector<Ouvrage> ouvrages;
    std::vector<Exemplaire> exemplaires;
    std::vector<Emprunt> emprunts;
};

}  // namespace uin::bibliotheque
