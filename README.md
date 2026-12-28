# Projet Fusion — `uin::bibliotheque`

Intégration des trois modules C++20 du projet `uin-campus` :
- `modules/bibliotheque` : objets valeurs (`Isbn`, `Cote`, `NumeroInventaire`), entités (`Ouvrage`, `Exemplaire`), `Catalogue` et validation métier (année `1450–2027`).
- `modules/uin-campus-main MOMO` : calculs, règles, saisie et version (`config.hpp`).
- `modules/uin-bibliotheque-main RUBI` : menu interactif et persistance CSV (`donnees/`).

## Compilation

### 1. Exécutable de tests métier (`test_fusion3.exe`)
```powershell
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror -I"build_gen" -I"modules\bibliotheque\include" -I"modules\uin-bibliotheque-main RUBI\include" -I"modules\uin-bibliotheque-main RUBI\app" -I"modules\uin-campus-main MOMO\include" modules\main.cpp modules\Types.cpp modules\Exemplaire.cpp modules\Ouvrage.cpp modules\Catalogue.cpp "modules\uin-bibliotheque-main RUBI\src\PersistanceBibliotheque.cpp" "modules\uin-campus-main MOMO\src\calculs.cpp" "modules\uin-campus-main MOMO\src\regles.cpp" "modules\uin-campus-main MOMO\src\saisie.cpp" "modules\uin-campus-main MOMO\src\version.cpp" -o test_fusion3.exe