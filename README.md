# RPG Creator

![C++](https://img.shields.io/badge/C++-17-blue)
![SFML](https://img.shields.io/badge/Graphics-SFML-orange)
![Qt5](https://img.shields.io/badge/UI-Qt5-green)
![Build](https://img.shields.io/badge/Build-Makefile-lightgrey)

RPG Creator est un éditeur de maps collaboratif (client/serveur) développé en C++ (Qt5 + SFML).
Le projet fournit un serveur central qui héberge les projets et plusieurs clients Qt/SFML qui se synchronisent en temps réel.

## Description

L'application permet de créer, éditer et partager des projets de maps tile/pixel avec :

- Gestion des comptes et authentification.
- Gestion de projets (création, listing, import/export).
- Editeur graphique : calques (pixel / object), outils (brush, eraser, selection), caméra et mini-map.
- Synchronisation collaborative : plusieurs clients peuvent éditer le même projet simultanément.

## Fonctionnalités principales

- Multi-utilisateurs et permissions (viewer/editor/owner).
- Calques pixel et object, avec verrouillage de couche (lock/unlock).
- Synchronisation en temps réel des pixels (diffs) et des métadonnées (noms de couche, visibilité, objets).
- Import de sprites, export d'images et export/import de l'état du projet en JSON.

## Architecture (aperçu)

Architecture client/serveur légère : un `server_app` central stocke les projets et diffuse les mises à jour, tandis que les clients (`client_app`) éditent localement et envoient des messages JSON. Les métadonnées (noms de couche, visibilité, offsets, objets) sont synchronisées via de petits broadcasts `project`, et les pixels via des diffs (`PIXEL_UPDATE`) pour conserver l'efficacité réseau.



## Prérequis

- g++ (>= 9) ou clang (C++17)
- make
- pkg-config
- Qt5 Widgets + Qt tools (moc)
- SFML (graphics, window, system)

Sur Ubuntu/WSL :

```bash
sudo apt update
sudo apt install -y build-essential make pkg-config libsfml-dev qtbase5-dev qttools5-dev
```

## Compilation

La compilation est pilotée par `build/Makefile`.

Depuis la racine du dépôt :

```bash
cd build
make # ou make -j4 pour compiler plus vite
```

Cibles utiles : `make`, `make client`, `make server`, `make clean`.

Les binaires se trouvent dans `build/` (`server_app`, `client_app`).

## Exécution

1. Lancer le serveur :

```bash
./build/server_app
```

2. Lancer un ou plusieurs clients (depuis la racine) :

```bash
./build/client_app
```

Éditer la même map depuis plusieurs clients permet de voir les changements de noms/visibilité/objets en temps réel.

## Parcours rapide

1. Démarrer `server_app`.
2. Ouvrir `client_app`, se connecter/créer un compte.
3. Ouvrir le `Gestionnaire de projets`, créer ou ouvrir un projet.
4. Éditer des calques : renommer / masquer / verrouiller ; les changements s'envoient au serveur et sont diffusés.

## Raccourcis utiles

Raccourcis clavier implémentés dans la fenêtre d'édition (voir `src/client/views/ProjectWindow.cpp`):

- `Esc` : revenir au menu (fermer l'éditeur)
- Déplacement caméra / curseur : `Z` (haut), `S` (bas), `Q` (gauche), `D` (droite)
- `N` : ajouter un *pixel layer*
- `V` : ajouter un *object layer* (si Ctrl+V alors `paste`)
- Outils rapides :
	- `Y` : outil `pixel brush`
	- `U` : outil `object brush`
	- `I` : outil `eraser`
	- `O` : outil `selection`
	- `P` : outil `decalage` (translate layer)
- Transformation & édition :
	- `E` : start scale (mise à l'échelle)
	- `R` : start rotate (rotation)
	- `Delete` : supprimer la sélection
- Copier / Coller : `Ctrl+C`, `Ctrl+V` (si `Ctrl+V` sans focus sur un champ, ajoute un object layer)
- Souris : clic gauche pour dessiner / placer objets; clic droit pour annuler la transformation en cours
- Molette : zoom avant/arrière lorsque le curseur sur la vue principale ou la mini-map
- **Drag & Drop** :
	- *Dans la liste des couches* : glisser-déposer une couche pour la réordonner (uniquement si le client est en mode `editor`)
	- *Sur la vue principale* : glisser-déposer des objets pour les déplacer (avec l'outil `DECALAGE` ou `SELECTION`)

Notes :
- Ces raccourcis correspondent aux événements définis dans `ProjectWindow::keyPressEvent`.
- Certains raccourcis (ex: copier/coller, suppression) dépendent du focus et de la sélection actuelle.


## Dépannage

- Si le client ne voit aucune modification des autres : vérifier que le serveur tourne, et que le client est en mode `editor` (permission d'édition).
- Vérifier les stdout pour les `PIXEL_UPDATE` reçus et les broadcasts.
- En cas de problème réseau sous WSL : tester avec `LIBGL_ALWAYS_SOFTWARE=1 QT_OPENGL=software`.

## Arborescence 

```text
group-6/
├── build/            # Makefile + binaires générés
│    └── Makefile
│   
├── data/                 
│    ├── chat             # historique chat par projets json
│    ├── projects         # fichiers json stockants les projets
│    └── users.json
├── src/
│   ├── client/       
│   │     ├── controllers/ 
│   │     ├── gameSFML/
│   │     ├── models/
│   │     ├── sync
│   │     ├── views
│   │     ├── common.hpp
│   │     └── main.cpp
│   │
│   ├── server/       
│   │     ├── dispatcher/ 
│   │     ├── handler/
│   │     ├── manager/
│   │     ├── net/
│   │     ├── state/
│   │     └── main.cpp
│   │
│   └── common/       
│   │     ├── message/ 
│   │     ├── model/
│   │     ├── Protocol/
│   │     └── Types/
│   │
├── lib/              # json.hpp
├── README.md
└── AUTHORS
```

## Auteurs

- Anas Wafik (000567509)
- Rayan Rabeh (000576232)
- Thibaut Props (000604917)
- Lucas De Keyser Lamberty (000609518)
- Hugo Tang (000567341)
- Charlie Lahoud (000567538)