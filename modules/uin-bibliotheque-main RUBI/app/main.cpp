// Application console uin-bibliotheque : options de la ligne de commande et lancement du menu.
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "Menu.hpp"
#include "Saisie.hpp"

namespace fs = std::filesystem;

namespace {

constexpr std::string_view kVersion = "0.6";

// Codes de retour (conventions du socle) : 0 succès, 1 erreur, 2 saisie interrompue.
constexpr int kSucces = 0;
constexpr int kErreur = 1;
constexpr int kInterrompu = 2;

/// Options de la ligne de commande. Invariant : `donnees` n'est jamais vide.
struct Options {
    bool aide = false;
    bool version = false;
    bool verbeux = false;
    std::optional<fs::path> campus;  // absent si --campus n'est pas donné
    fs::path donnees = "donnees";
};

/// Valeur qui suit une option, ou erreur si elle manque.
std::string valeur_de(const std::vector<std::string>& args, std::size_t& i) {
    if (i + 1 >= args.size() || args[i + 1].starts_with("--"))
        throw std::invalid_argument("l'option " + args[i] + " attend une valeur");
    return args[++i];
}

/// @throws std::invalid_argument si une option est inconnue ou sans valeur.
Options analyser(const std::vector<std::string>& args) {
    Options o;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto& a = args[i];
        if (a == "--aide") o.aide = true;
        else if (a == "--version") o.version = true;
        else if (a == "--verbeux") o.verbeux = true;
        else if (a == "--campus") o.campus = fs::path(valeur_de(args, i));
        else if (a == "--donnees") o.donnees = fs::path(valeur_de(args, i));
        else throw std::invalid_argument("option inconnue : " + a);
    }
    return o;
}

void afficher_aide(std::ostream& out) {
    out << "Usage : uin-bibliotheque [options]\n\n"
           "Options :\n"
           "  --aide             affiche cette aide\n"
           "  --version          affiche la version\n"
           "  --verbeux          messages détaillés\n"
           "  --campus FICHIER   fichier du campus UIN (étudiants, enseignants)\n"
           "  --donnees DOSSIER  dossier des CSV de la bibliothèque (défaut : donnees)\n\n"
           "Codes de retour : 0 succès, 1 erreur, 2 saisie interrompue.\n";
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // affichage correct des accents dans la console Windows
#endif
    try {
        const Options o = analyser(std::vector<std::string>(argv + 1, argv + argc));

        if (o.aide) { afficher_aide(std::cout); return kSucces; }
        if (o.version) { std::cout << "uin-bibliotheque " << kVersion << '\n'; return kSucces; }

        if (o.campus && !fs::exists(*o.campus))
            throw std::runtime_error("fichier campus introuvable : " + o.campus->string());

        if (o.verbeux) {
            std::cout << "[verbeux] campus  : " << (o.campus ? o.campus->string() : "(aucun)") << '\n'
                      << "[verbeux] donnees : " << o.donnees.string() << '\n';
        }
        // Provisoire : tout matricule non vide est accepté (sera remplacé par le socle UIN).
        const auto matricule_connu = [](const std::string& m) { return !m.empty(); };
        uin::bibliotheque::executer_menu(std::cin, std::cout, o.donnees, matricule_connu, o.verbeux);
        return kSucces;
    } catch (const uin::bibliotheque::EntreeInterrompue& e) {
        std::cerr << "\nErreur : " << e.what() << '\n';
        return kInterrompu;
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << "\nEssayez --aide.\n";
        return kErreur;
    }
}
