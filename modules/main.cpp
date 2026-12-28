#include "uincampus/bibliotheque/Catalogue.hpp"
#include "uincampus/bibliotheque/Exemplaire.hpp"
#include "uincampus/bibliotheque/Ouvrage.hpp"
#include "uincampus/bibliotheque/Types.hpp"

#include <cassert>
#include <chrono>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

namespace {

template <typename Fn>
void verifier_exception(const char* nom_test, Fn&& fn) {
    bool levee = false;
    try {
        fn();
    } catch (const uin::bibliotheque::ErreurBibliotheque& ex) {
        levee = true;
        std::cout << "[OK] " << nom_test << " -> " << ex.what() << '\n';
    } catch (const std::exception& ex) {
        std::cerr << "[FAIL] " << nom_test << " -> exception inattendue : " << ex.what() << '\n';
        assert(false);
    }
    if (!levee) {
        std::cerr << "[FAIL] " << nom_test << " -> aucune ErreurBibliotheque levee\n";
        assert(false);
    }
}

void executer_tests_limites() {
    using namespace uin::bibliotheque;

    // 1. Validations Ouvrage
    verifier_exception("Ouvrage titre vide", [] {
        Ouvrage(
            Isbn{"978-2-212-12345-6"},
            "",
            std::vector<std::string>{"Claire Martin"},
            std::chrono::year{2024},
            Cote{"INFO-101"});
    });

    verifier_exception("Ouvrage sans auteur", [] {
        Ouvrage(
            Isbn{"978-2-212-12345-6"},
            "Titre valide",
            std::vector<std::string>{},
            std::chrono::year{2024},
            Cote{"INFO-101"});
    });

    verifier_exception("Ouvrage auteur vide", [] {
        Ouvrage(
            Isbn{"978-2-212-12345-6"},
            "Titre valide",
            std::vector<std::string>{""},
            std::chrono::year{2024},
            Cote{"INFO-101"});
    });

    verifier_exception("Ouvrage annee invalide", [] {
        Ouvrage(
            Isbn{"978-2-212-12345-6"},
            "Titre valide",
            std::vector<std::string>{"Claire Martin"},
            std::chrono::year::min(),
            Cote{"INFO-101"});
    });

    // 2. Exemplaires sur un Ouvrage
    Ouvrage livre{
        Isbn{"978-2-212-12345-6"},
        "Algorithmique",
        std::vector<std::string>{"Claire Martin"},
        std::chrono::year{2024},
        Cote{"INFO-101"}};

    verifier_exception("Exemplaire ISBN discordant", [&] {
        livre.ajouter_exemplaire(
            Exemplaire{NumeroInventaire{"INV-001"}, Isbn{"978-2-10-080000-0"}});
    });

    livre.ajouter_exemplaire(
        Exemplaire{NumeroInventaire{"INV-001"}, Isbn{"978-2-212-12345-6"}});
    assert(livre.nombre_exemplaires_disponibles() == 1);

    verifier_exception("Doublon numero inventaire", [&] {
        livre.ajouter_exemplaire(
            Exemplaire{NumeroInventaire{"INV-001"}, Isbn{"978-2-212-12345-6"}});
    });

    assert(!livre.trouver_exemplaire(NumeroInventaire{"INV-ABSENT"}).has_value());
    assert(livre.trouver_exemplaire_mutable(NumeroInventaire{"INV-ABSENT"}) == nullptr);
    assert(livre.trouver_exemplaire_mutable(NumeroInventaire{"INV-001"}) != nullptr);

    // 3. Recherches absentes dans Catalogue
    Catalogue cat;
    cat.ajouter_ouvrage(livre);
    assert(!cat.trouver_par_isbn(Isbn{"978-0-00-000000-0"}).has_value());
    assert(cat.rechercher_par_titre("IntrouvableXYZ").empty());
    assert(cat.rechercher_par_auteur("AuteurInconnu").empty());
    assert(cat.rechercher_par_cote(Cote{"ZZ-999"}).empty());

    std::cout << "[OK] Tous les tests limites et exceptions ont reussi.\n";
}

} // namespace

int main() {
    using namespace uin::bibliotheque;

    try {
        Catalogue catalogue;

        Ouvrage livre1(
            Isbn{"978-2-212-12345-6"},
            "Algorithmique et structures de donnees",
            std::vector<std::string>{"Claire Martin", "Paul Durand"},
            std::chrono::year{2024},
            Cote{"INFO-101"});

        Ouvrage livre2(
            Isbn{"978-2-10-080000-0"},
            "Introduction aux bases de donnees",
            std::vector<std::string>{"Paul Durand"},
            std::chrono::year{2023},
            Cote{"INFO-202"});

        catalogue.ajouter_ouvrage(livre1);
        catalogue.ajouter_ouvrage(livre2);

        std::cout << "Nombre d'ouvrages dans le catalogue : " << catalogue.taille() << '\n';

        const auto trouve = catalogue.trouver_par_isbn(Isbn{"978-2-212-12345-6"});
        if (trouve.has_value()) {
            std::cout << "Trouve par ISBN : " << trouve->titre() << '\n';
        }

        const auto par_titre = catalogue.rechercher_par_titre("donnees");
        std::cout << "Resultats recherche titre (donnees) : " << par_titre.size() << '\n';

        const auto par_auteur = catalogue.rechercher_par_auteur("durand");
        std::cout << "Resultats recherche auteur (durand) : " << par_auteur.size() << '\n';

        const auto par_cote = catalogue.rechercher_par_cote(Cote{"INFO-101"});
        std::cout << "Resultats recherche cote (INFO-101) : " << par_cote.size() << '\n';

        executer_tests_limites();

        return 0;
    } catch (const ErreurBibliotheque& ex) {
        std::cerr << "Erreur metier : " << ex.what() << '\n';
        return 1;
    }
}