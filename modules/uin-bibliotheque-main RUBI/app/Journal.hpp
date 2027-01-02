#pragma once
// Journal des opérations de l'application.
// Rôle : garder une trace horodatée de « qui a fait quoi » dans un fichier texte.
// Invariant : chaque ligne a le format « AAAA-MM-JJ HH:MM:SS UTC | utilisateur | action ».
// (Provisoire : à remplacer par l'interface uin::Journal du socle.)
#include <chrono>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <utility>

namespace uin::bibliotheque {

class JournalFichier {
public:
    explicit JournalFichier(std::filesystem::path fichier) : fichier_(std::move(fichier)) {}

    /// Ajoute une ligne au journal. Si le fichier est inaccessible, rien n'est écrit :
    /// le journal ne doit jamais interrompre le programme.
    void ecrire(const std::string& utilisateur, const std::string& action) const {
        std::ofstream out(fichier_, std::ios::app);
        if (!out) return;
        const auto maintenant = std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
        out << std::format("{:%Y-%m-%d %H:%M:%S} UTC | {} | {}\n", maintenant, utilisateur, action);
    }

private:
    std::filesystem::path fichier_;
};

}  // namespace uin::bibliotheque
