# Viazel Simulation

<div align="center">

**Un atelier orbital interactif pour explorer la gravitation newtonienne dans le système solaire.**

![C++20](https://img.shields.io/badge/C%2B%2B-20-4f76a8?logo=cplusplus&logoColor=white)
![OpenGL](https://img.shields.io/badge/OpenGL-4.1-5586a4?logo=opengl&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-4.2+-064f8c?logo=cmake&logoColor=white)

</div>

---

## Présentation

**Viazel Simulation** est un simulateur gravitationnel N-corps en temps réel où chaque corps céleste attire tous les autres selon la loi de la gravitation universelle de Newton.

L'application propose une interface interactive avec caméra libre, mode bac à sable (lancement de corps au clic-glisser), scénarios prédéfinis, télémétrie énergétique en direct et intégration temporellement réversible.

## Fonctionnalités

- **Simulation N-corps temps réel** avec intégrateur symplectique **Velocity-Verlet** (réversible dans le temps).
- **Scénarios prédéfinis** : Système solaire complet (9 corps), Système solaire interne, Étoile binaire (Alpha & Beta + planètes circumbinaires) et Passage de comète.
- **Caméra interactive** : déplacement libre (pan), zoom fluide à la molette (`0.25x` à `25x`), suivi d'astre, sélection directe au clic et bascule **Échelle logarithmique / linéaire**.
- **Mode Bac à sable (Slingshot)** : configurez un astre (nom, masse, rayon, couleur) et lancez-le par clic-glisser avec aperçu en direct de sa vitesse ou insertion automatique en orbite circulaire.
- **Physique configurable** : multiplicateur de gravité $G$ (`0.1x` à `3.0x`), collisions avec fusion conservant la quantité de mouvement, inversion du temps et avance pas-à-pas (`+1 jour`).
- **Télémétrie & graphiques temps réel** : énergies ($K$, $U$, $E$), dérive relative $\Delta E / E_0$ (en ppm), moment cinétique, éléments osculateurs instantanés ($a$, $e$) et courbes distance / vitesse.
- **Rendu & ergonomie** : anneaux de Saturne et d'Uranus, grille polaire graduée en AU, vecteurs gravité `g` et vitesse `v`, infobulle au survol et mode HUD plein écran (`H`).

## Aperçu du fonctionnement

```text
Jupiter ───── Venus ───── Terre
   \                        /
    \  gravitation          /
     \                    /
      └──── Soleil ─────┘
```

Chaque corps calcule l'accélération produite par tous les autres corps, puis son mouvement est intégré dans le temps. Les unités sont normalisées en années, unités astronomiques (AU) et masses solaires afin de reproduire fidèlement les mouvements orbitaux.

> En mode logarithmique, les distances radiales sont compressées pour garder tout le système solaire lisible à l'écran ; basculez en mode **Linéaire** pour observer les proportions réelles.

---

## Prérequis

| Outil | Version recommandée |
|---|---|
| Compilateur C/C++ | C++20 |
| CMake | 4.2 ou supérieur |
| Ninja | Recommandé |
| OpenGL | 4.1 ou supérieur |
| GLFW | 3 |
| GLM | Toute version récente |

Les sources de Dear ImGui sont incluses comme sous-module Git.

## Installation

### macOS

1. Installez les outils avec [Homebrew](https://brew.sh/) :

```bash
brew install cmake ninja glfw glm
```

2. Clonez le dépôt avec ses sous-modules :

```bash
git clone --recurse-submodules https://github.com/Viazel/ViazelSimulation.git
cd ViazelSimulation
```

Si le dépôt est déjà cloné :

```bash
git submodule update --init --recursive
```

3. Configurez, compilez et lancez les tests :

```bash
cmake -S . -B build -G Ninja
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

4. Lancez l'application :

```bash
./build/learn
```

### Linux

Sur Ubuntu ou Debian :

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build \
  libglfw3-dev libglm-dev libgl1-mesa-dev
```

Puis :

```bash
git clone --recurse-submodules https://github.com/Viazel/ViazelSimulation.git
cd ViazelSimulation
cmake -S . -B build -G Ninja
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/learn
```

### Windows

Avec **Visual Studio 2022** et [vcpkg](https://vcpkg.io/) :

```powershell
.\vcpkg install glfw3 glm --triplet=x64-windows
git clone --recurse-submodules https://github.com/Viazel/ViazelSimulation.git
cd ViazelSimulation

cmake -S . -B build `
  -G "Visual Studio 17 2022" `
  -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/chemin/vers/vcpkg/scripts/buildsystems/vcpkg.cmake

cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\learn.exe
```

---

## Utilisation & Raccourcis

### Contrôles souris

- **Clic gauche sur un astre** : sélectionner le corps céleste.
- **Glisser (gauche, droit ou milieu)** : déplacer librement la caméra (pan).
- **Molette** : zoomer / dézoomer (`0.25x` – `25x`).
- **Mode Slingshot (onglet Bac à sable)** : clic-glisser pour lancer un nouvel astre avec la vitesse désirée.

### Raccourcis clavier

| Touche | Action |
|---|---|
| `Espace` | Pause / Reprendre |
| `R` | Réinitialiser le scénario actuel |
| `C` | Recentrer la vue et réinitialiser le zoom |
| `F` | Activer / désactiver le suivi de l'astre sélectionné |
| `T` | Afficher / masquer les trajectoires |
| `G` | Afficher / masquer le vecteur gravité `g` |
| `V` | Afficher / masquer le vecteur vitesse `v` |
| `H` | Basculer le mode HUD minimaliste (masquer le panneau) |
| `1` – `9` | Sélectionner rapidement un astre |

---

## Structure du projet

```text
ViazelSimulation/
├── .github/workflows/
│   ├── ci.yml               # Compilation et tests CTest sur Pull Requests
│   └── release.yml          # Publication automatique des binaires sur main
├── CMakeLists.txt           # Configuration CMake (viazel_core, learn, viazel_tests)
├── external/imgui/          # Sous-module Dear ImGui
├── include/
│   ├── glad/ & KHR/         # En-têtes GLAD & Khronos
│   └── viazel/
│       ├── Types.hpp        # Structures de données et constantes physiques
│       ├── SolarSystem.hpp  # Simulation N-corps, presets et télémétrie
│       ├── SolarRenderer.hpp# Projection caméra et rendu OpenGL/ImGui
│       └── ControlPanel.hpp # Interface à onglets et raccourcis clavier
├── src/
│   ├── glad.c               # Chargement des fonctions OpenGL
│   ├── SolarSystem.cpp      # Intégrateur Verlet, collisions, éléments osculateurs
│   ├── SolarRenderer.cpp    # Rendu étoiles, anneaux, grille polaire, slingshot
│   ├── ControlPanel.cpp     # Panneau de contrôle Dear ImGui et graphiques
│   └── main.cpp             # Point d'entrée et boucle GLFW
└── tests/
    └── SolarSystemTests.cpp # Suite de tests unitaires CTest
```

## Tests unitaires & CI

La bibliothèque physique `viazel_core` est isolée de l'interface graphique, permettant d'exécuter les tests de physique orbitale sans contexte OpenGL :

- Conservation de l'énergie, de la quantité de mouvement et du moment cinétique.
- Validation des périodes orbitales de Kepler (Mercure, Terre, Jupiter).
- Symétrie et réversibilité temporelle de l'intégrateur Velocity-Verlet.
- Scénarios prédéfinis, multiplicateur $G$, fusion par collision et éléments osculateurs.

Chaque Pull Request vers `main` exécute automatiquement `.github/workflows/ci.yml` (Linux, macOS, Windows).

## Licence

Ce projet est distribué sous licence MIT. Consultez le fichier [LICENSE](LICENSE) pour le texte complet.
