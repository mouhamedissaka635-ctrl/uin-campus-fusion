#pragma once
// Menu interactif de l'application (version enrichie).
// Rôle : permettre de consulter, rechercher, modifier, sauvegarder et exporter les données.
// Invariant : `bib` ne contient que des données cohérentes (références valides, ISBN et inventaires uniques).
#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>

#include "Journal.hpp"
#include "Saisie.hpp"
#include "uincampus/bibliotheque/PersistanceBibliotheque.hpp"

namespace uin::bibliotheque {
namespace menu_detail {

inline Date aujourdhui() {
    return Date{std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now())};
}

inline Date ajouter_jours(const Date& d, int n) {
    return Date{std::chrono::sys_days{d} + std::chrono::days{n}};
}

/// Nombre de jours de `a` à `b` (positif si `b` est après `a`).
inline int jours_entre(const Date& a, const Date& b) {
    return static_cast<int>((std::chrono::sys_days{b} - std::chrono::sys_days{a}).count());
}

inline std::string jma(const Date& d) {
    return std::format("{:02}/{:02}/{:04}", static_cast<unsigned>(d.day()), static_cast<unsigned>(d.month()),
                       static_cast<int>(d.year()));
}

inline std::string libelle(EtatExemplaire e) {
    switch (e) {
        case EtatExemplaire::Disponible: return "disponible";
        case EtatExemplaire::Emprunte: return "emprunté";
        case EtatExemplaire::Perdu: return "perdu";
        case EtatExemplaire::EnReparation: return "en réparation";
    }
    return "inconnu";
}

/// Recherche insensible à la casse.
inline bool contient(std::string_view texte, std::string_view motif) {
    if (motif.empty()) return true;
    const auto r = std::ranges::search(texte, motif, [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    });
    return !r.empty();
}

inline std::string titre_de(const Bibliotheque& bib, const std::string& isbn) {
    const auto it = std::ranges::find(bib.ouvrages, isbn, &Ouvrage::isbn);
    return it == bib.ouvrages.end() ? "(inconnu)" : it->titre;
}

inline std::string titre_exemplaire(const Bibliotheque& bib, const std::string& inventaire) {
    const auto it = std::ranges::find(bib.exemplaires, inventaire, &Exemplaire::inventaire);
    return it == bib.exemplaires.end() ? "(inconnu)" : titre_de(bib, it->isbn);
}

inline std::string coupe(const std::string& s, std::size_t n) {
    return s.size() <= n ? s : s.substr(0, n - 1) + ".";
}

// ---------- Affichages ----------

inline void lister_ouvrages(std::ostream& out, const Bibliotheque& bib) {
    if (bib.ouvrages.empty()) { out << "Aucun ouvrage.\n"; return; }
    out << std::format("{:<12} {:<30} {:<20} {:<9} {:<6} {}\n", "ISBN", "Titre", "Auteurs", "Cote", "Année", "Dispo");
    for (const auto& o : bib.ouvrages) {
        const auto dispo = std::ranges::count_if(bib.exemplaires, [&](const Exemplaire& e) {
            return e.isbn == o.isbn && e.etat == EtatExemplaire::Disponible;
        });
        out << std::format("{:<12} {:<30} {:<20} {:<9} {:<6} {}\n", o.isbn, coupe(o.titre, 30), coupe(o.auteurs, 20),
                           o.cote, o.annee, dispo);
    }
}

inline void lister_exemplaires(std::ostream& out, const Bibliotheque& bib) {
    if (bib.exemplaires.empty()) { out << "Aucun exemplaire.\n"; return; }
    out << std::format("{:<10} {:<12} {:<30} {}\n", "Inventaire", "ISBN", "Titre", "État");
    for (const auto& e : bib.exemplaires)
        out << std::format("{:<10} {:<12} {:<30} {}\n", e.inventaire, e.isbn, coupe(titre_de(bib, e.isbn), 30),
                           libelle(e.etat));
}

inline void lister_emprunts(std::ostream& out, const Bibliotheque& bib, bool seulement_retards) {
    const Date today = aujourdhui();
    int nb = 0;
    for (const auto& p : bib.emprunts) {
        const int retard = jours_entre(p.echeance, today);
        if (seulement_retards && retard <= 0) continue;
        if (nb++ == 0)
            out << std::format("{:<10} {:<10} {:<26} {:<11} {:<11} {}\n", "Matricule", "Inventaire", "Titre", "Début",
                               "Échéance", "Situation");
        const std::string situation = retard > 0 ? std::format("EN RETARD de {} j", retard)
                                                 : std::format("à rendre dans {} j", -retard);
        out << std::format("{:<10} {:<10} {:<26} {:<11} {:<11} {}\n", p.matricule, p.inventaire,
                           coupe(titre_exemplaire(bib, p.inventaire), 26), jma(p.debut), jma(p.echeance), situation);
    }
    if (nb == 0) out << (seulement_retards ? "Aucun emprunt en retard.\n" : "Aucun emprunt en cours.\n");
}

inline void sous_menu_lister(std::istream& in, std::ostream& out, const Bibliotheque& bib) {
    while (true) {
        out << "\n--- Lister ---\n1. Ouvrages\n2. Exemplaires\n3. Emprunts en cours\n4. Emprunts en retard\n0. Retour\n";
        switch (lire_entier(in, out, "Votre choix", 0, 4)) {
            case 1: lister_ouvrages(out, bib); break;
            case 2: lister_exemplaires(out, bib); break;
            case 3: lister_emprunts(out, bib, false); break;
            case 4: lister_emprunts(out, bib, true); break;
            default: return;
        }
    }
}

inline void rechercher(std::istream& in, std::ostream& out, const Bibliotheque& bib) {
    const auto motif = lire_champ(in, out, "Mot recherché (titre, auteur ou cote)", true);
    Bibliotheque trouves;
    for (const auto& o : bib.ouvrages)
        if (contient(o.titre, motif) || contient(o.auteurs, motif) || contient(o.cote, motif))
            trouves.ouvrages.push_back(o);
    trouves.exemplaires = bib.exemplaires;  // pour afficher les exemplaires disponibles
    if (trouves.ouvrages.empty()) { out << "Aucun ouvrage ne correspond à « " << motif << " ».\n"; return; }
    lister_ouvrages(out, trouves);
    out << trouves.ouvrages.size() << " résultat(s).\n";
}

// ---------- Modifications (retournent la ligne de journal, vide si rien n'a changé) ----------

inline std::string ajouter_ouvrage(std::istream& in, std::ostream& out, Bibliotheque& bib) {
    Ouvrage o;
    while (true) {
        o.isbn = lire_champ(in, out, "ISBN (ligne vide pour annuler)", false);
        if (o.isbn.empty()) { out << "Annulé.\n"; return {}; }
        if (std::ranges::find(bib.ouvrages, o.isbn, &Ouvrage::isbn) == bib.ouvrages.end()) break;
        out << "  Cet ISBN existe déjà.\n";
    }
    o.titre = lire_champ(in, out, "Titre", true);
    o.auteurs = lire_champ(in, out, "Auteurs (peut rester vide)", false);
    o.cote = lire_champ(in, out, "Cote (peut rester vide)", false);
    o.annee = lire_entier(in, out, "Année de publication (1450 à 2100)", 1450, 2100);
    out << "Ouvrage « " << o.titre << " » ajouté.\n";
    std::string trace = "ajout de l'ouvrage " + o.isbn;
    bib.ouvrages.push_back(std::move(o));
    return trace;
}

inline std::string ajouter_exemplaire(std::istream& in, std::ostream& out, Bibliotheque& bib) {
    if (bib.ouvrages.empty()) { out << "Ajoutez d'abord un ouvrage.\n"; return {}; }
    std::string isbn;
    while (true) {
        isbn = lire_champ(in, out, "ISBN de l'ouvrage (ligne vide pour annuler)", false);
        if (isbn.empty()) { out << "Annulé.\n"; return {}; }
        if (std::ranges::find(bib.ouvrages, isbn, &Ouvrage::isbn) != bib.ouvrages.end()) break;
        out << "  ISBN inconnu : utilisez « Lister » pour voir les ouvrages.\n";
    }
    std::string inventaire;
    while (true) {
        inventaire = lire_champ(in, out, "Numéro d'inventaire (ligne vide pour annuler)", false);
        if (inventaire.empty()) { out << "Annulé.\n"; return {}; }
        if (std::ranges::find(bib.exemplaires, inventaire, &Exemplaire::inventaire) == bib.exemplaires.end()) break;
        out << "  Ce numéro d'inventaire existe déjà.\n";
    }
    bib.exemplaires.push_back(Exemplaire{inventaire, isbn, EtatExemplaire::Disponible});
    out << "Exemplaire " << inventaire << " ajouté (disponible).\n";
    return "ajout de l'exemplaire " + inventaire;
}
/// Règle provisoire selon le matricule (ENS = enseignant).
struct Regle { int quota; int jours; };

inline Regle regle_pour(const std::string& matricule) {
    if (matricule.starts_with("ENS")) return {8, 30};
    return {3, 14};
}
inline std::string enregistrer_emprunt(std::istream& in, std::ostream& out, Bibliotheque& bib,
                                const VerificateurMatricule& matricule_connu) {
    std::string matricule;
    while (true) {
        matricule = lire_champ(in, out, "Matricule de l'usager (ligne vide pour annuler)", false);
        if (matricule.empty()) { out << "Annulé.\n"; return {}; }
        if (matricule_connu(matricule)) break;
        out << "  Matricule inconnu.\n";
    }
    const Regle regle = regle_pour(matricule);
    if (std::ranges::count(bib.emprunts, matricule, &Emprunt::matricule) >= regle.quota) {
        out << "  Quota atteint (" << regle.quota << " ouvrages).\n";
        return {};
    }
    auto ex = bib.exemplaires.end();
    while (true) {
        const auto inventaire = lire_champ(in, out, "Numéro d'inventaire (ligne vide pour annuler)", false);
        if (inventaire.empty()) { out << "Annulé.\n"; return {}; }
        ex = std::ranges::find(bib.exemplaires, inventaire, &Exemplaire::inventaire);
        if (ex == bib.exemplaires.end())
            out << "  Exemplaire inconnu.\n";
        else if (ex->etat != EtatExemplaire::Disponible)
            out << "  Cet exemplaire n'est pas disponible (" << libelle(ex->etat) << ").\n";
        else
            break;
    }
    const int jours = regle.jours;
    const Date debut = aujourdhui();
    const Date echeance = ajouter_jours(debut, jours);
    ex->etat = EtatExemplaire::Emprunte;
    bib.emprunts.push_back(Emprunt{matricule, ex->inventaire, debut, echeance});
    out << "Emprunt enregistré : à rendre le " << jma(echeance) << ".\n";
    return "emprunt de " + ex->inventaire + " par " + matricule;
}

inline std::string enregistrer_retour(std::istream& in, std::ostream& out, Bibliotheque& bib) {
    while (true) {
        const auto inventaire = lire_champ(in, out, "Numéro d'inventaire rendu (ligne vide pour annuler)", false);
        if (inventaire.empty()) { out << "Annulé.\n"; return {}; }
        const auto emp = std::ranges::find(bib.emprunts, inventaire, &Emprunt::inventaire);
        if (emp == bib.emprunts.end()) { out << "  Cet exemplaire n'est pas emprunté.\n"; continue; }
        const int retard = jours_entre(emp->echeance, aujourdhui());
        bib.emprunts.erase(emp);
        const auto ex = std::ranges::find(bib.exemplaires, inventaire, &Exemplaire::inventaire);
        if (ex != bib.exemplaires.end()) ex->etat = EtatExemplaire::Disponible;
        out << "Retour enregistré";
        if (retard > 0) out << " : EN RETARD de " << retard << " jour(s). Suspension : " << retard << " jour(s)";
        out << ".\n";
        return "retour de " + inventaire + (retard > 0 ? " (en retard de " + std::to_string(retard) + " j)" : "");
    }
}

inline void aide_rapide(std::ostream& out) {
    out << "\n--- Aide rapide ---\n"
           "Charger        : lit les 3 fichiers CSV du dossier de données (ouvrages, exemplaires, emprunts).\n"
           "Sauvegarder    : réécrit ces fichiers avec l'état courant.\n"
           "Lister, Rechercher, Rapport : consultation, sans modification.\n"
           "Ajouter, Emprunt, Retour    : modifient les données EN MÉMOIRE seulement ;\n"
           "                 pensez à sauvegarder (option 2). Une étoile * signale les modifications en attente.\n"
           "Exporter       : produit un fichier CSV lisible dans Excel (séparateur « ; », accents conservés).\n"
           "Identification : le matricule saisi (option 11) est noté dans le journal acces.log,\n"
           "                 enregistré à côté des fichiers de données.\n"
           "Astuce         : une ligne vide annule la plupart des saisies.\n";
}

}  // namespace menu_detail

/// Exécute le menu jusqu'à « Quitter ». Les erreurs de fichier sont affichées puis le menu continue.
/// Une modification non sauvegardée est signalée par une étoile et confirmée avant de quitter.
/// Chaque opération est notée dans le journal « acces.log » du dossier de données.
/// @throws EntreeInterrompue si l'entrée est fermée pendant une saisie.
inline void executer_menu(std::istream& in, std::ostream& out, const std::filesystem::path& dossier,
                          const VerificateurMatricule& matricule_connu, bool verbeux) {
    using namespace menu_detail;
    Bibliotheque bib;  // vide tant que rien n'est chargé
    bool charge = false;
    bool modifie = false;
    std::string utilisateur = "anonyme";
    const JournalFichier journal(dossier / "acces.log");
    const auto trace = [&](const std::string& action) { journal.ecrire(utilisateur, action); };
    const auto appliquer = [&](const std::string& detail) {
        if (detail.empty()) return;
        modifie = true;
        trace(detail);
    };
    trace("début de session");
    while (true) {
        out << "\n=== Bibliothèque UIN ===   Utilisateur : " << utilisateur
            << (modifie ? "   [* modifications non sauvegardées]" : "") << "\n"
            << " -- Données --\n"
               "  1. Charger les données\n"
               "  2. Sauvegarder les données\n"
               " -- Consulter --\n"
               "  3. Lister (ouvrages, exemplaires, emprunts, retards)\n"
               "  4. Rechercher un ouvrage\n"
               "  5. Afficher le rapport\n"
               " -- Gérer --\n"
               "  6. Ajouter un ouvrage\n"
               "  7. Ajouter un exemplaire\n"
               "  8. Enregistrer un emprunt\n"
               "  9. Enregistrer un retour\n"
               " -- Export et session --\n"
               " 10. Exporter les emprunts (CSV pour tableur)\n"
               " 11. Changer d'utilisateur (s'identifier)\n"
               " 12. Aide rapide\n"
               "  0. Quitter\n";
        const int choix = lire_entier(in, out, "Votre choix", 0, 12);
        try {
            switch (choix) {
                case 0:
                    if (!modifie || lire_oui_non(in, out, "Des modifications ne sont pas sauvegardées. Quitter quand même")) {
                        trace("fin de session");
                        return;
                    }
                    break;
                case 1:
                    if (modifie && !lire_oui_non(in, out, "Les modifications non sauvegardées seront perdues. Continuer"))
                        break;
                    bib = charger(dossier, matricule_connu);
                    charge = true;
                    modifie = false;
                    trace("chargement des données");
                    out << "Données chargées depuis " << dossier.string() << ".\n";
                    if (verbeux)
                        out << "[verbeux] " << bib.ouvrages.size() << " ouvrage(s), " << bib.exemplaires.size()
                            << " exemplaire(s), " << bib.emprunts.size() << " emprunt(s).\n";
                    break;
                case 2:
                    if (!charge && !lire_oui_non(in, out, "Rien n'a été chargé : la sauvegarde remplacerait les fichiers par ces données. Continuer"))
                        break;
                    sauvegarder(dossier, bib);
                    charge = true;
                    modifie = false;
                    trace("sauvegarde des données");
                    out << "Données sauvegardées dans " << dossier.string() << ".\n";
                    break;
                case 3: sous_menu_lister(in, out, bib); break;
                case 4: rechercher(in, out, bib); break;
                case 5: afficher_rapport(out, bib); break;
                case 6: appliquer(ajouter_ouvrage(in, out, bib)); break;
                case 7: appliquer(ajouter_exemplaire(in, out, bib)); break;
                case 8: appliquer(enregistrer_emprunt(in, out, bib, matricule_connu)); break;
                case 9: appliquer(enregistrer_retour(in, out, bib)); break;
                case 10: {
                    const auto nom = lire_champ(in, out, "Nom du fichier d'export (ex. emprunts_export.csv)", true);
                    exporter_emprunts_csv(nom, bib);
                    trace("export des emprunts vers " + nom);
                    out << "Export écrit dans " << nom << ".\n";
                    break;
                }
                case 11: {
                    const auto m = lire_champ(in, out, "Votre matricule (ligne vide pour vous déconnecter)", false);
                    if (m.empty()) {
                        trace("déconnexion");
                        utilisateur = "anonyme";
                        out << "Vous êtes déconnecté (anonyme).\n";
                    } else if (matricule_connu(m)) {
                        utilisateur = m;
                        trace("connexion");
                        out << "Bonjour " << m << ".\n";
                    } else {
                        trace("accès refusé (matricule inconnu : " + m + ")");
                        out << "Accès refusé : matricule inconnu.\n";
                    }
                    break;
                }
                case 12: aide_rapide(out); break;
                default: break;
            }
        } catch (const ErreurPersistance& e) {
            trace(std::string("erreur : ") + e.what());
            out << "Erreur : " << e.what() << '\n';  // données en mémoire inchangées (garantie forte)
        }
    }
}

}  // namespace uin::bibliotheque
