#include "uincampus/bibliotheque/PersistanceBibliotheque.hpp"

#include <algorithm>
#include <charconv>
#include <format>
#include <fstream>
#include <ostream>
#include <set>
#include <utility>

namespace fs = std::filesystem;

namespace uin::bibliotheque {
namespace {

using Champs = std::vector<std::string>;
struct Ligne {
    std::size_t numero;
    Champs champs;
};

[[noreturn]] void echec(const fs::path& f, std::size_t n, const std::string& cause) {
    throw ErreurPersistance(std::format("{} (ligne {}) : {}", f.string(), n, cause));
}

Champs decouper(const std::string& s) {
    Champs r;
    std::size_t debut = 0;
    while (true) {
        const auto pos = s.find(';', debut);
        if (pos == std::string::npos) {
            r.push_back(s.substr(debut));
            return r;
        }
        r.push_back(s.substr(debut, pos - debut));
        debut = pos + 1;
    }
}

std::vector<Ligne> lire(const fs::path& f, std::size_t nb_colonnes) {
    std::ifstream in(f, std::ios::binary);
    if (!in) throw ErreurPersistance(std::format("{} : fichier introuvable ou illisible", f.string()));
    std::vector<Ligne> lignes;
    std::string s;
    std::size_t n = 0;
    while (std::getline(in, s)) {
        ++n;
        if (n == 1 && s.starts_with("\xEF\xBB\xBF")) s.erase(0, 3);
        if (!s.empty() && s.back() == '\r') s.pop_back();
        if (n == 1 || s.empty()) continue;  // en-tête et lignes vides
        auto champs = decouper(s);
        if (champs.size() != nb_colonnes)
            echec(f, n, std::format("{} champs attendus, {} trouvés", nb_colonnes, champs.size()));
        lignes.push_back({n, std::move(champs)});
    }
    return lignes;
}

int entier(const fs::path& f, std::size_t n, const std::string& s) {
    int v{};
    const auto [fin, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (s.empty() || ec != std::errc{} || fin != s.data() + s.size())
        echec(f, n, std::format("entier invalide : '{}'", s));
    return v;
}

Date date(const fs::path& f, std::size_t n, const std::string& s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-')
        echec(f, n, std::format("date invalide (AAAA-MM-JJ attendu) : '{}'", s));
    const int a = entier(f, n, s.substr(0, 4));
    const int m = entier(f, n, s.substr(5, 2));
    const int j = entier(f, n, s.substr(8, 2));
    const Date d{std::chrono::year{a}, std::chrono::month{static_cast<unsigned>(m)},
                 std::chrono::day{static_cast<unsigned>(j)}};
    if (m < 1 || j < 1 || !d.ok()) echec(f, n, std::format("date inexistante : '{}'", s));
    return d;
}

std::string texte(const Date& d) {
    return std::format("{:04}-{:02}-{:02}", static_cast<int>(d.year()),
                       static_cast<unsigned>(d.month()), static_cast<unsigned>(d.day()));
}

std::string etat_texte(EtatExemplaire e) {
    switch (e) {
        case EtatExemplaire::Disponible: return "disponible";
        case EtatExemplaire::Emprunte: return "emprunte";
        case EtatExemplaire::Perdu: return "perdu";
        case EtatExemplaire::EnReparation: return "en_reparation";
    }
    return "disponible";
}

EtatExemplaire etat(const fs::path& f, std::size_t n, const std::string& s) {
    for (auto e : {EtatExemplaire::Disponible, EtatExemplaire::Emprunte, EtatExemplaire::Perdu,
                   EtatExemplaire::EnReparation})
        if (etat_texte(e) == s) return e;
    echec(f, n, std::format("état inconnu : '{}'", s));
}

void non_vide(const fs::path& f, std::size_t n, const std::string& nom, const std::string& v) {
    if (v.empty()) echec(f, n, std::format("champ '{}' vide", nom));
}

void champ_sur(const fs::path& f, const std::string& v) {
    if (v.find_first_of(";\n\r") != std::string::npos)
        throw ErreurPersistance(std::format("{} : la valeur '{}' contient ';' ou un saut de ligne", f.string(), v));
}

std::ofstream ouvrir(const fs::path& f) {
    std::ofstream out(f, std::ios::binary | std::ios::trunc);
    if (!out) throw ErreurPersistance(std::format("{} : impossible d'écrire", f.string()));
    return out;
}

void verifier_ecriture(std::ofstream& out, const fs::path& f) {
    out.flush();
    if (!out) throw ErreurPersistance(std::format("{} : échec d'écriture", f.string()));
}

}  // namespace

Bibliotheque charger(const fs::path& dossier, const VerificateurMatricule& matricule_connu) {
    Bibliotheque bib;
    std::set<std::string> isbns, inventaires;

    const auto fo = dossier / "ouvrages.csv";
    for (const auto& [n, c] : lire(fo, 5)) {
        non_vide(fo, n, "isbn", c[0]);
        non_vide(fo, n, "titre", c[1]);
        if (!isbns.insert(c[0]).second) echec(fo, n, std::format("ISBN en double : {}", c[0]));
        const int annee = entier(fo, n, c[4]);
        if (annee < 1450 || annee > 2100) echec(fo, n, std::format("année hors limites : {}", annee));
        bib.ouvrages.push_back({c[0], c[1], c[2], c[3], annee});
    }

    const auto fe = dossier / "exemplaires.csv";
    for (const auto& [n, c] : lire(fe, 3)) {
        non_vide(fe, n, "inventaire", c[0]);
        if (!isbns.contains(c[1])) echec(fe, n, std::format("ISBN inconnu : {}", c[1]));
        if (!inventaires.insert(c[0]).second)
            echec(fe, n, std::format("numéro d'inventaire en double : {}", c[0]));
        bib.exemplaires.push_back({c[0], c[1], etat(fe, n, c[2])});
    }

    const auto fp = dossier / "emprunts.csv";
    std::set<std::string> en_cours;
    for (const auto& [n, c] : lire(fp, 4)) {
        if (!matricule_connu(c[0])) echec(fp, n, std::format("matricule inconnu : {}", c[0]));
        if (!inventaires.contains(c[1])) echec(fp, n, std::format("exemplaire inconnu : {}", c[1]));
        if (!en_cours.insert(c[1]).second)
            echec(fp, n, std::format("exemplaire {} emprunté deux fois", c[1]));
        const Date debut = date(fp, n, c[2]);
        const Date echeance = date(fp, n, c[3]);
        if (echeance < debut) echec(fp, n, "échéance antérieure au début de l'emprunt");
        bib.emprunts.push_back({c[0], c[1], debut, echeance});
    }
    return bib;
}

void sauvegarder(const fs::path& dossier, const Bibliotheque& bib) {
    // Validation complète avant toute écriture.
    const auto fo = dossier / "ouvrages.csv", fe = dossier / "exemplaires.csv",
               fp = dossier / "emprunts.csv";
    for (const auto& o : bib.ouvrages)
        for (const auto* v : {&o.isbn, &o.titre, &o.auteurs, &o.cote}) champ_sur(fo, *v);
    for (const auto& e : bib.exemplaires) { champ_sur(fe, e.inventaire); champ_sur(fe, e.isbn); }
    for (const auto& p : bib.emprunts) { champ_sur(fp, p.matricule); champ_sur(fp, p.inventaire); }

    std::error_code ec;
    fs::create_directories(dossier, ec);
    {
        auto out = ouvrir(fo);
        out << "isbn;titre;auteurs;cote;annee\n";
        for (const auto& o : bib.ouvrages)
            out << o.isbn << ';' << o.titre << ';' << o.auteurs << ';' << o.cote << ';' << o.annee << '\n';
        verifier_ecriture(out, fo);
    }
    {
        auto out = ouvrir(fe);
        out << "inventaire;isbn;etat\n";
        for (const auto& e : bib.exemplaires)
            out << e.inventaire << ';' << e.isbn << ';' << etat_texte(e.etat) << '\n';
        verifier_ecriture(out, fe);
    }
    {
        auto out = ouvrir(fp);
        out << "matricule;inventaire;debut;echeance\n";
        for (const auto& p : bib.emprunts)
            out << p.matricule << ';' << p.inventaire << ';' << texte(p.debut) << ';' << texte(p.echeance) << '\n';
        verifier_ecriture(out, fp);
    }
}

void exporter_emprunts_csv(const fs::path& fichier, const Bibliotheque& bib) {
    auto out = ouvrir(fichier);
    out << "\xEF\xBB\xBF" << "Matricule;Exemplaire;Titre;Début;Échéance\n";
    for (const auto& p : bib.emprunts) {
        std::string titre;
        const auto ex = std::ranges::find(bib.exemplaires, p.inventaire, &Exemplaire::inventaire);
        if (ex != bib.exemplaires.end()) {
            const auto ou = std::ranges::find(bib.ouvrages, ex->isbn, &Ouvrage::isbn);
            if (ou != bib.ouvrages.end()) titre = ou->titre;
        }
        champ_sur(fichier, titre);
        auto jma = [](const Date& d) {
            return std::format("{:02}/{:02}/{:04}", static_cast<unsigned>(d.day()),
                               static_cast<unsigned>(d.month()), static_cast<int>(d.year()));
        };
        out << p.matricule << ';' << p.inventaire << ';' << titre << ';' << jma(p.debut) << ';'
            << jma(p.echeance) << '\n';
    }
    verifier_ecriture(out, fichier);
}

void afficher_rapport(std::ostream& sortie, const Bibliotheque& bib) {
    auto compter = [&](EtatExemplaire e) { return std::ranges::count(bib.exemplaires, e, &Exemplaire::etat); };
    sortie << "=== Rapport de la bibliothèque ===\n"
           << "Ouvrages        : " << bib.ouvrages.size() << '\n'
           << "Exemplaires     : " << bib.exemplaires.size() << '\n'
           << "  disponibles   : " << compter(EtatExemplaire::Disponible) << '\n'
           << "  empruntés     : " << compter(EtatExemplaire::Emprunte) << '\n'
           << "  perdus        : " << compter(EtatExemplaire::Perdu) << '\n'
           << "  en réparation : " << compter(EtatExemplaire::EnReparation) << '\n'
           << "Emprunts en cours : " << bib.emprunts.size() << '\n';
}

}  // namespace uin::bibliotheque
