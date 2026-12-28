#pragma once
// Menu interactif de l'application (étape 4).
#include <filesystem>
#include <iostream>
#include <string>

#include "Saisie.hpp"
#include "uincampus/bibliotheque/PersistanceBibliotheque.hpp"

namespace uin::bibliotheque {

/// Exécute le menu jusqu'à « Quitter ». Les erreurs de fichier sont affichées puis le menu continue.
/// @throws EntreeInterrompue si l'entrée est fermée pendant une saisie.
inline void executer_menu(std::istream& in, std::ostream& out, const std::filesystem::path& dossier,
                          const VerificateurMatricule& matricule_connu, bool verbeux) {
    Bibliotheque bib;  // vide tant que rien n'est chargé
    while (true) {
        out << "\n=== Bibliotheque UIN ===\n"
               "1. Charger les donnees\n"
               "2. Afficher le rapport\n"
               "3. Exporter les emprunts (CSV pour tableur)\n"
               "4. Sauvegarder les donnees\n"
               "0. Quitter\n";
        const int choix = lire_entier(in, out, "Votre choix", 0, 4);
        try {
            switch (choix) {
                case 0: return;
                case 1:
                    bib = charger(dossier, matricule_connu);
                    out << "Données chargées depuis " << dossier.string() << ".\n";
                    if (verbeux)
                        out << "[verbeux] " << bib.ouvrages.size() << " ouvrage(s), " << bib.exemplaires.size()
                            << " exemplaire(s), " << bib.emprunts.size() << " emprunt(s).\n";
                    break;
                case 2: afficher_rapport(out, bib); break;
                case 3: {
                    const auto nom = lire_texte(in, out, "Nom du fichier d'export (ex. emprunts_export.csv)");
                    exporter_emprunts_csv(nom, bib);
                    out << "Export écrit dans " << nom << ".\n";
                    break;
                }
                case 4:
                    sauvegarder(dossier, bib);
                    out << "Données sauvegardées dans " << dossier.string() << ".\n";
                    break;
                default: break;
            }
        } catch (const ErreurPersistance& e) {
            out << "Erreur : " << e.what() << '\n';  // données en mémoire inchangées (garantie forte)
        }
    }
}

}  // namespace uin::bibliotheque
