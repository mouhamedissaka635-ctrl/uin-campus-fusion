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

    afficher_rapport(std::cout, bib);
    std::cout << (echecs == 0 ? "\nTous les cas passent.\n" : "\nDes cas échouent.\n");
    return echecs == 0 ? 0 : 1;
}
