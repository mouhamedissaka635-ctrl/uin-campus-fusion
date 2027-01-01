// Programme de vérification (ET-30/31 niveau de base) : cas nominaux, erreurs, aller-retour.
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "uincampus/bibliotheque/PersistanceBibliotheque.hpp"

namespace fs = std::filesystem;
using namespace uin::bibliotheque;

namespace {
int echecs = 0;
void cas(const std::string& nom, bool ok) {
    std::cout << (ok ? "[OK]     " : "[ÉCHEC]  ") << nom << '\n';
    if (!ok) ++echecs;
}
bool connu(const std::string& m) { return m == "E001" || m == "P001"; }

void ecrire(const fs::path& f, const std::string& s) { std::ofstream(f, std::ios::binary) << s; }

fs::path dossier_valide(const std::string& nom) {
    const auto d = fs::temp_directory_path() / nom;
    fs::create_directories(d);
    ecrire(d / "ouvrages.csv", "isbn;titre;auteurs;cote;annee\n978-1;C++ moderne;Stroustrup;005.13;2022\n");
    ecrire(d / "exemplaires.csv", "inventaire;isbn;etat\nINV1;978-1;emprunte\nINV2;978-1;disponible\n");
    ecrire(d / "emprunts.csv", "matricule;inventaire;debut;echeance\nE001;INV1;2026-12-01;2026-12-15\n");
    return d;
}
template <class F> bool leve(F&& f) {
    try { f(); } catch (const ErreurPersistance& e) { std::cout << "         -> " << e.what() << '\n'; return true; }
    return false;
}
}  // namespace

int main() {
    const auto d = dossier_valide("uin_verif_ok");
    const auto bib = charger(d, connu);
    cas("1. chargement nominal", bib.ouvrages.size() == 1 && bib.exemplaires.size() == 2 && bib.emprunts.size() == 1);

    const auto d2 = fs::temp_directory_path() / "uin_verif_rt";
    sauvegarder(d2, bib);
    const auto bib2 = charger(d2, connu);
    cas("2. aller-retour par fichier", bib2.emprunts.size() == 1 && bib2.emprunts[0].echeance == bib.emprunts[0].echeance &&
                                         bib2.ouvrages[0].titre == "C++ moderne");

    auto d3 = dossier_valide("uin_verif_e1");
    ecrire(d3 / "emprunts.csv", "matricule;inventaire;debut;echeance\nZ999;INV1;2026-12-01;2026-12-15\n");
    cas("3. erreur : matricule inconnu", leve([&] { (void)charger(d3, connu); }));

    auto d4 = dossier_valide("uin_verif_e2");
    ecrire(d4 / "ouvrages.csv", "isbn;titre;auteurs;cote;annee\n978-1;A;B;C;2020\n978-1;D;E;F;2021\n");
    cas("4. erreur : ISBN en double", leve([&] { (void)charger(d4, connu); }));

    auto d5 = dossier_valide("uin_verif_e3");
    ecrire(d5 / "emprunts.csv", "matricule;inventaire;debut;echeance\nE001;INV1;2026-02-30;2026-12-15\n");
    cas("5. erreur : date inexistante", leve([&] { (void)charger(d5, connu); }));

    cas("6. erreur : fichier absent", leve([&] { (void)charger(fs::temp_directory_path() / "uin_inexistant", connu); }));

    const auto csv = d / "export.csv";
    exporter_emprunts_csv(csv, bib);
    std::ifstream in(csv, std::ios::binary);
    std::string debut(3, ' ');
    in.read(debut.data(), 3);
    cas("7. export CSV avec BOM UTF-8", debut == "\xEF\xBB\xBF");


    // --- Cas supplémentaires : limites, formats et robustesse ---
    const std::string entetes_o = "isbn;titre;auteurs;cote;annee\n";
    const std::string entetes_e = "inventaire;isbn;etat\n";
    const std::string entetes_p = "matricule;inventaire;debut;echeance\n";

    const auto d8 = fs::temp_directory_path() / "uin_verif_vide";
    fs::create_directories(d8);
    ecrire(d8 / "ouvrages.csv", entetes_o);
    ecrire(d8 / "exemplaires.csv", entetes_e);
    ecrire(d8 / "emprunts.csv", entetes_p);
    const auto vide = charger(d8, connu);
    cas("8. limite : fichiers avec seulement les en-tetes (donnees vides)",
        vide.ouvrages.empty() && vide.exemplaires.empty() && vide.emprunts.empty());

    auto d9 = dossier_valide("uin_verif_e4");
    ecrire(d9 / "ouvrages.csv", entetes_o + "978-1;Titre;Auteur;005\n");
    cas("9. erreur : mauvais nombre de colonnes", leve([&] { (void)charger(d9, connu); }));

    auto d10 = dossier_valide("uin_verif_e5");
    ecrire(d10 / "exemplaires.csv", entetes_e + "INV1;978-1;disponible\nINV1;978-1;perdu\n");
    cas("10. erreur : numero d'inventaire en double", leve([&] { (void)charger(d10, connu); }));

    auto d11 = dossier_valide("uin_verif_e6");
    ecrire(d11 / "emprunts.csv", entetes_p + "E001;INV1;2026-12-01;2026-12-15\nP001;INV1;2026-12-02;2026-12-16\n");
    cas("11. erreur : exemplaire emprunte deux fois", leve([&] { (void)charger(d11, connu); }));

    auto d12 = dossier_valide("uin_verif_e7");
    ecrire(d12 / "exemplaires.csv", entetes_e + "INV1;978-XXX;disponible\n");
    cas("12. erreur : ISBN inconnu dans un exemplaire", leve([&] { (void)charger(d12, connu); }));

    auto d13 = dossier_valide("uin_verif_e8");
    ecrire(d13 / "emprunts.csv", entetes_p + "E001;INV1;2026-12-15;2026-12-01\n");
    cas("13. erreur : echeance anterieure au debut", leve([&] { (void)charger(d13, connu); }));

    Bibliotheque mauvaise = bib;
    mauvaise.ouvrages[0].titre = "Titre;avec point-virgule";
    cas("14. erreur : sauvegarde refusee si une valeur contient ';'",
        leve([&] { sauvegarder(fs::temp_directory_path() / "uin_verif_sav", mauvaise); }));

    const auto d15 = fs::temp_directory_path() / "uin_verif_crlf";
    fs::create_directories(d15);
    ecrire(d15 / "ouvrages.csv", "\xEF\xBB\xBF" + std::string("isbn;titre;auteurs;cote;annee\r\n978-1;Titre;Auteur;005;2020\r\n"));
    ecrire(d15 / "exemplaires.csv", "\xEF\xBB\xBF" + std::string("inventaire;isbn;etat\r\nINV1;978-1;disponible\r\n"));
    ecrire(d15 / "emprunts.csv", "\xEF\xBB\xBF" + std::string("matricule;inventaire;debut;echeance\r\n"));
    const auto crlf = charger(d15, connu);
    cas("15. robustesse : fichiers Windows (BOM et fins de ligne CRLF)",
        crlf.ouvrages.size() == 1 && crlf.ouvrages[0].titre == "Titre" && crlf.exemplaires.size() == 1);

    afficher_rapport(std::cout, bib);
    std::cout << (echecs == 0 ? "\nTous les cas passent.\n" : "\nDes cas échouent.\n");
    return echecs == 0 ? 0 : 1;
}
