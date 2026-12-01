# Viazel Simulation

<div align="center">

**Un atelier orbital interactif pour explorer la gravitation newtonienne dans le système solaire.**

![C++20](https://img.shields.io/badge/C%2B%2B-20-4f76a8?logo=cplusplus&logoColor=white)
![OpenGL](https://img.shields.io/badge/OpenGL-4.1-5586a4?logo=opengl&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-4.2+-064f8c?logo=cmake&logoColor=white)

</div>

---

## Présentation

**Viazel Simulation** affiche une simulation du système solaire où chaque corps céleste attire tous les autres selon la loi de la gravitation universelle.

L'application propose une interface graphique claire, des trajectoires animées, des guides orbitaux et des informations détaillées sur le corps sélectionné.

## Fonctionnalités

- Simulation en temps réel de neuf corps : le Soleil, Mercure, Vénus, la Terre, Mars, Jupiter, Saturne, Uranus et Neptune.
- Intégration physique par la méthode vitesse-position de Verlet.
- Visualisation des trajectoires simulées.
- Guides orbitaux de référence.
- Affichage du vecteur de gravité du corps sélectionné.
- Contrôle de la vitesse, du zoom et de la pause.
- Données dynamiques : distance, vitesse, masse, excentricité, période et accélération.
- Interface moderne réalisée avec Dear ImGui.

## Aperçu du fonctionnement

```text
Jupiter ───── Venus ───── Terre
   \                        /
    \  gravitation          /
     \                    /
      └──── Soleil ─────┘
```

Chaque corps calcule l'accélération produite par tous les autres corps, puis son mouvement est intégré dans le temps. Les unités sont normalisées en années, unités astronomiques et masses solaires afin de reproduire approximativement les mouvements orbitaux.

> Les tailles des planètes et l'échelle radiale sont volontairement accentuées pour garder une visualisation lisible.

---

## Prérequis

Vous aurez besoin de :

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

3. Configurez et compilez :

```bash
cmake -S . -B build -G Ninja
cmake --build build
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
cmake --build build
./build/learn
```

Selon la distribution, les paquets `GLFW` et `GLM` peuvent avoir des noms différents.

### Windows

La méthode la plus simple consiste à utiliser **Visual Studio 2022**, avec la charge de travail **Développement Desktop en C++** (incluant MSVC et les outils CMake), ainsi que vcpkg. Le générateur CMake `Visual Studio 17 2022` ne fonctionne pas si Visual Studio ou ses outils C++ ne sont pas installés.

1. Installez [Visual Studio 2022](https://visualstudio.microsoft.com/) et sélectionnez la charge de travail **Développement Desktop en C++**.
2. Installez [vcpkg](https://vcpkg.io/) et branchez son intégration :

```powershell
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install
```

3. Installez les bibliothèques :

```powershell
.\vcpkg install glfw3 glm --triplet=x64-windows
```

4. Clonez puis configurez le projet depuis PowerShell :

```powershell
git clone --recurse-submodules https://github.com/Viazel/ViazelSimulation.git
cd ViazelSimulation

cmake -S . -B build `
  -G "Visual Studio 17 2022" `
  -A x64 `
  -DCMAKE_TOOLCHAIN_FILE=C:/chemin/vers/vcpkg/scripts/buildsystems/vcpkg.cmake

cmake --build build --config Release
```

Remplacez `C:/chemin/vers/vcpkg` par l'emplacement réel de votre dossier vcpkg.

L'exécutable se trouve généralement ici :

```powershell
.\build\Release\learn.exe
```

---

## Utilisation

L'application démarre sur la Terre. Depuis le panneau de contrôle à gauche :

| Contrôle | Action |
|---|---|
| **Pause / Reprendre** | Suspend ou relance la simulation. |
| **Réinitialiser** | Restaure toutes les positions, vitesses et trajectoires initiales. |
| **Jours / seconde** | Accélère ou ralentit le temps simulé. |
| **Zoom** | Modifie l'échelle globale de la vue. |
| **Trajectoires simulées** | Affiche ou masque les traces laissées par les planètes. |
| **Orbites de référence** | Affiche ou masque les ellipses approximatives. |
| **Vecteur gravité g** | Affiche la direction de l'accélération pour le corps choisi. |
| **Corps céleste** | Sélectionne un astre pour consulter ses données. |

## Compilation

Pour une compilation optimisée :

```bash
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

Pour nettoyer une configuration CMake :

```bash
rm -rf build
```

## Structure du projet

```text
ViazelSimulation/
├── CMakeLists.txt       # Configuration CMake de l'application
├── external/
│   └── imgui/           # Sous-module Dear ImGui
├── include/
│   ├── glad/            # En-têtes GLAD
│   └── KHR/             # En-têtes Khronos
├── src/
│   ├── glad.c           # Chargement des fonctions OpenGL
│   └── main.cpp         # Simulation, interface et rendu
└── build/               # Dossier de compilation généré
```

## Architecture technique

- **GLFW** crée la fenêtre et gère les événements.
- **GLAD** charge les fonctions de l'API OpenGL.
- **GLM** fournit les vecteurs bidimensionnels utilisés par la physique.
- **Dear ImGui** affiche le panneau de contrôle.
- **OpenGL** dessine l'arrière-plan, les étoiles, les corps et les trajectoires.
- **CMake** assemble la bibliothèque ImGui et l'exécutable `learn`.

### Modèle physique

La simulation utilise :

- une constante gravitationnelle normalisée ;
- des données orbitales réalistes pour les demi-grands axes, les excentricités et les anomalies ;
- l'intégration de Verlet pour limiter les dérives numériques ;
- un pas adaptatif calculé à partir du nombre de jours simulés par seconde ;
- un transfert du centre de masse et de la quantité de mouvement pour stabiliser le repère.

---

## Dépannage

### `glfw3` ou `glm` est introuvable

Vérifiez que les bibliothèques sont installées et visibles par CMake :

```bash
cmake -S . -B build -G Ninja
```

Avec vcpkg, ajoutez à chaque configuration :

```bash
-DCMAKE_TOOLCHAIN_FILE=/chemin/vers/vcpkg/scripts/buildsystems/vcpkg.cmake
```

### Les sous-modules ImGui sont absents

```bash
git submodule sync --recursive
git submodule update --init --recursive
```

### La fenêtre n'apparaît pas

Vérifiez que votre machine prend en charge le contexte OpenGL 4.1 demandé par l'application et que les pilotes graphiques sont à jour.

### La compilation échoue avec une ancienne version de CMake

Mettez CMake à jour. Le projet demande au minimum la version **4.2**.

---

## Licence

Ce projet est distribué sous licence MIT. Consultez le fichier [LICENSE](LICENSE) pour le texte complet.

## Releases automatiques

Chaque push sur la branche `main` déclenche le workflow GitHub Actions
[Release automatique](.github/workflows/release.yml).

Le workflow compile l'application sur trois plateformes et joint les archives correspondantes à la release :

| Plateforme | Archive publiée |
|---|---|
| Linux x86_64 | `ViazelSimulation-linux-x86_64.tar.gz` |
| macOS arm64 | `ViazelSimulation-macos-arm64.tar.gz` |
| Windows x86_64 | `ViazelSimulation-windows-x86_64.zip` |

Chaque archive contient l'exécutable et un fichier `LISEZMOI.txt`. L'archive macOS inclut également la bibliothèque GLFW. Les releases sont identifiées par le commit et leur description liste les modifications des commits inclus dans le push.
