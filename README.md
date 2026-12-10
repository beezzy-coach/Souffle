# 🌬️ Souffle

> Un **capteur citoyen de qualité de l'air** : un petit boîtier posé sur un balcon mesure les particules fines, et une carte montre en direct l'air de chaque quartier, avec les couleurs de l'indice ATMO. Du matériel à 40 €, du code ouvert, des données ouvertes.

**Souffle est un projet open source** développé ticket après ticket, avec une revue de code systématique.

Le squelette fonctionne déjà de bout en bout (capteurs simulés → firmware C → UDP → passerelle C++ → API → carte). Les fonctionnalités manquantes sont marquées dans le code par :

```c
// TODO: À implémenter par le développeur (SOU-0XX)
```

… et chaque `SOU-0XX` correspond à une User Story détaillée dans le [backlog du wiki](https://github.com/beezzy-coach/Souffle/wiki/Backlog) et à une **issue GitHub** suivie sur le **kanban du projet**.

> 💡 **Pas besoin de carte électronique pour commencer.** Le *simulateur* fait tourner le vrai code du firmware sur votre ordinateur : il fabrique les mêmes octets qu'un capteur PMS5003 ou SHT31 et envoie les mesures de 6 capteurs fictifs autour de Grenoble. Seuls les tickets ESP32 (SOU-019, SOU-020, SOU-024, SOU-049) demandent du matériel.

---

## 🧱 Stack

| Couche | Techno |
|---|---|
| Firmware (capteur) | C11 portable ; drivers PMS5003 (particules) et SHT31 (température, humidité) |
| Cible matérielle | ESP32 (ESP-IDF v5) ; build « hôte » + simulateur pour développer sans matériel |
| Passerelle | C++17, bibliothèque standard + sockets POSIX (UDP pour les capteurs, HTTP pour l'API) |
| Carte | HTML, CSS, JavaScript sans framework, Leaflet + OpenStreetMap |
| Build et tests | CMake, CTest, AddressSanitizer / UBSan |
| Infra locale | Docker Compose |
| Référence | [Indice ATMO 2021](https://www.atmo-france.org/) (seuils PM2.5 / PM10) |

## 🚀 Démarrage rapide

**Prérequis :** [Docker Desktop](https://www.docker.com/products/docker-desktop/) et Git. C'est tout.

```bash
git clone https://github.com/beezzy-coach/Souffle.git
cd Souffle
cp .env.example .env
docker compose up --build
```

Puis ouvrir :

| Service | URL |
|---|---|
| 🗺️ Carte | http://localhost:8080 |
| 🔌 API — santé | http://localhost:8080/health |
| 📡 API — capteurs | http://localhost:8080/api/stations |

Le simulateur envoie une mesure par capteur toutes les 5 secondes. Pour voir passer les pics de pollution de 8 h et 18 h sans attendre, la journée simulée est accélérée (1 seconde = 1 minute).

### Sans Docker (Linux, macOS ou WSL)

```bash
# Prérequis : CMake ≥ 3.16 et un compilateur C/C++ (gcc ou clang)
cmake -S . -B build
cmake --build build -j

# Terminal 1 — passerelle
./build/gateway/souffle-gateway

# Terminal 2 — simulateur de capteurs
./build/firmware/souffle-sim
```

> 💡 Si la passerelle n'est pas joignable, la carte affiche des **données factices** (avec un bandeau d'avertissement) : vous pouvez travailler sur l'interface seule, en ouvrant `gateway/web/index.html` avec un petit serveur (`python3 -m http.server -d gateway/web`).

### Commandes utiles

```bash
ctest --test-dir build --output-on-failure            # tous les tests
cmake -S . -B build-asan -DSOUFFLE_SANITIZERS=ON      # build avec détection des erreurs mémoire
cmake --build build-asan && ctest --test-dir build-asan
SOUFFLE_ONCE=1 ./build/firmware/souffle-sim           # une seule salve de mesures, affichée à l'écran
docker compose logs -f gateway                        # journaux de la passerelle
docker compose down                                   # tout arrêter
```

## 📚 Documentation

Toute la documentation du projet vit dans le **[wiki](https://github.com/beezzy-coach/Souffle/wiki)**. Chaque membre de l'équipe peut la compléter et la corriger directement, sans passer par une Pull Request (règles dans [CONTRIBUTING.md](CONTRIBUTING.md#documentation-wiki)).

| Page du wiki | Contenu |
|---|---|
| [Cahier des charges](https://github.com/beezzy-coach/Souffle/wiki/Cahier-des-charges) | Personas, règles métier, périmètre, glossaire |
| [Architecture technique](https://github.com/beezzy-coach/Souffle/wiki/Architecture) | Composants, protocole capteur → passerelle, API, arborescence |
| [Maquettes](https://github.com/beezzy-coach/Souffle/wiki/Maquettes) | Maquettes texte des écrans de la carte |
| [Matériel](https://github.com/beezzy-coach/Souffle/wiki/Materiel) | Composants, câblage, compilation pour ESP32 |
| [Backlog](https://github.com/beezzy-coach/Souffle/wiki/Backlog) | User Stories classées par difficulté |
| [Contribuer](CONTRIBUTING.md) | Prendre un ticket, workflow Git, revue de code, documentation |

## ✅ Avancement

L'état des fonctionnalités (fait / à faire) est tenu à jour sur la [page d'accueil du wiki](https://github.com/beezzy-coach/Souffle/wiki), et le détail ticket par ticket dans les [issues](https://github.com/beezzy-coach/Souffle/issues).

## 💬 Communication

L'équipe échange dans **[Discussions](https://github.com/beezzy-coach/Souffle/discussions)** (annonces, questions techniques, entraide, idées, points hebdo, sondages). Présentez-vous dans le message de bienvenue épinglé ! Les règles d'usage sont dans [CONTRIBUTING.md](CONTRIBUTING.md).

## 🤝 Contribuer

Lisez [CONTRIBUTING.md](CONTRIBUTING.md), choisissez un ticket 🟢 dans la colonne **À faire** du kanban et lancez-vous !

## 📄 Licence

MIT.
