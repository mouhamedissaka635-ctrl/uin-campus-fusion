#pragma once
#include <filesystem>
#include <functional>
#include <iosfwd>
#include <stdexcept>
#include <string>

#include "uincampus/bibliotheque/Provisoire.hpp"

namespace uin::bibliotheque {

/// Erreur de lecture/écriture d'un fichier de données.
/// Rôle : signaler un fichier absent, mal formé ou incohérent.
/// Invariant : le message est non vide et contient le fichier, la ligne (si elle existe) et la cause.
class ErreurPersistance : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/// Vérifie qu'un matricule existe dans le socle (injecté, pour ne pas dépendre du socle ici).
using VerificateurMatricule = std::function<bool(const std::string&)>;

/// Charge ouvrages.csv, exemplaires.csv, emprunts.csv depuis `dossier`.
/// Invariant garanti : les données retournées sont cohérentes (pas de doublon, références valides).
/// @throws ErreurPersistance au premier problème rencontré. Garantie forte : rien n'est retourné.
[[nodiscard]] Bibliotheque charger(const std::filesystem::path& dossier,
                                   const VerificateurMatricule& matricule_connu);

/// Écrit les trois fichiers CSV (séparateur ';').
/// @throws ErreurPersistance si une valeur contient ';' ou un saut de ligne, ou si l'écriture échoue.
void sauvegarder(const std::filesystem::path& dossier, const Bibliotheque& bib);

/// Export des emprunts pour un tableur français : BOM UTF-8, ';' et dates JJ/MM/AAAA.
void exporter_emprunts_csv(const std::filesystem::path& fichier, const Bibliotheque& bib);

/// Rapport à l'écran : nombre d'ouvrages, exemplaires par état, emprunts en cours.
void afficher_rapport(std::ostream& sortie, const Bibliotheque& bib);

}  // namespace uin::bibliotheque
