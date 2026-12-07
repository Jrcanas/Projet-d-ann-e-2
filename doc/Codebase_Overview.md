# Codebase Overview

But: Ce document donne une vue d'ensemble du projet pour les examinateurs : rôle de chaque dossier et classe, flux critiques, et réponses aux petites questions d'implémentation.

## 1. Objectif
Fournir un résumé clair et navigable du code pour que chaque membre de l'équipe puisse expliquer :
- l'architecture serveur et client
- le flux de synchronisation temps réel
- où trouver les handlers/implémentations

## 2. Structure du projet (racine)
- `src/` : code source principal
  - `client/` : client Qt + SFML (controllers, views, gameSFML, common client model)
  - `common/` : modèles partagés, protocoles, types
  - `server/` : serveur (handlers, managers, dispatcher, state, net)
- `data/` : fichiers persistés (`users.json`, `projects/<id>.json`)
- `diagrams/` : fichiers Mermaid pour slides
- `doc/` : documentation (ce fichier)

## 3. Composants clés et rôle (serveur)
### MessageDispatcher (`src/server/main.cpp` / dispatcher)
- Point d'entrée pour les messages bruts reçus depuis les clients.
- Possède des instances des différents Handlers et appelle `dispatch(rawMessage, client)`.
- Rôle : parser le `type` du message et rediriger vers le handler approprié.

### Handlers (`src/server/handler/*.cpp/.hpp`)
Chaque handler reçoit un `Message` et un `ClientConnection&`. Il fait validation + logique métier minimale puis délègue aux managers.
- `ConnectHandler` : login/register, gestion connexion/déconnexion, met à jour `ClientRegistry`.
- `ProjectHandler` : CRUD projets, gestion membre/roles, invite codes, broadcast de notifications via `ClientRegistry`.
- `LayerHandler` : lock/unlock couches, opérations liées aux couches (verrouillage, notifications).
- `PixelUpdateHandler` : reçoit `PIXEL_UPDATE` (draw commands or pixel diffs), valide permissions, met à jour cache RAM via `ProjectManager`, puis `broadcastUpdate()`.
- `SpriteHandler` : traitement import sprites (base64 → fichier dans `assets/sprites`).
- `ChatHandler` : envoi/lecture d'historique de chat, persistance via `ServerState`.

Points remarquables : handlers ne font pas la persistance brute ; ils délèguent aux Managers.

### Managers (`src/server/manager/*.cpp/.hpp`)
- `ProjectManager` : logique principale des projets (create/join/regenerate invite/roles), implémente le cache pixel RAM `pixelCacheByProject`, gère `maybeSaveProjectsWithCache()` (sauvegarde périodique), lock layers.
  - Structures importantes : `PixelKey` (pack x,y), `LayerPixelCache` = `unordered_map<PixelKey, CachedPixel>`, `ProjectPixelCache`.
  - Save interval : `SAVE_INTERVAL = 30s` (voir `maybeSaveProjectsWithCache`).
- `UserManager` : opérations utilisateurs (lookup, sessions) — délégation vers ServerState pour persistance.
- `ChatManager` : lecture/écriture historique chat via `ServerState`.

### ServerState (`src/server/state/ServerState.*`)
- Abstraction de la persistance JSON : load/save users, projects, chat history.
- Stocke sur disque : `data/users.json`, `data/projects/<id>.json`, `data/chat/<id>.json`.

### ClientRegistry (`src/server/handler/ClientRegistry.*`)
- Singletons responsable de la liste des connexions actives par `ProjectID`.
- Méthodes : `registerClient`, `unregisterClient`, `getClientsForProject(projectId, exclude)`, `clearProject`, etc.
- Utilisé par handlers pour broadcast (ex: `PixelUpdateHandler::broadcastUpdate()` appelle `getClientsForProject()`).

### Net / ClientConnection
- Classe qui encapsule la socket/non-blocking I/O et méthodes `send()` / `isAuthenticated()` / `getAuthenticatedUserId()`.

## 4. Composants clés (client)
- `client/controllers/` : controllers Qt qui produisent/consomment messages JSON vers le serveur.
- `client/views/` : vues Qt (LoginView, HudView, ProjectWindow, MainWindow)
- `client/gameSFML/` : intégration SFML pour rendu (QSFMLCanvas, GameCamera, Map, Layer, brushes).
- `client/models/` : miroir local des modèles (Project, Layer, Pixel) pour l'affichage.

Notes : l'UI utilise `QSFMLCanvas` pour afficher la map SFML à l'intérieur d'un widget Qt.

## 5. Flux critique : Synchronisation des pixels (résumé technique)
- Client envoie `PIXEL_UPDATE` contenant `project_id`, `layer_id`, `draw_commands` ou `pixels`.
- `MessageDispatcher` → `PixelUpdateHandler::handle()`
  - Vérifie `require_ack` flag (ACK optionnel)
  - Vérifie `userCanEdit()` via `ProjectManager`
  - Appelle `ProjectManager::applyDrawCommands()` ou `updatePixelDiff()` → écrit dans cache RAM
  - `PixelUpdateHandler::broadcastUpdate()` → récupère clients via `ClientRegistry::getClientsForProject()` et envoie serialisé
- `ProjectManager` : stocke dans `pixelCacheByProject[projectId][layerId]` (unordered_map PixelKey→CachedPixel) pour accès rapide
- `maybeSaveProjectsWithCache()` : déclenchée après opérations et forceSave optionnel. Sauvegarde si `now - lastSaveTime >= SAVE_INTERVAL` (30s)

## 6. Points d'attention / risques connus
- Thread-safety : certaines collections (ex: `projects`, `_lockedLayers`, pixel cache) ne sont pas toutes protégées par mutex partout — attention si on ajoute threads supplémentaires.
- Opérations longues (I/O) : la conception évite blocage UI en réalisant la plupart des opérations en non-blocking / asynchrone.

## 7. Foire aux questions rapides (prépa profs)
Q: Comment trouver le handler pour un message ?
A: Cherche le `Protocol::` type (dans `common/Protocol`) et le switch dans `MessageDispatcher` qui appelle le handler.

Q: Où sont vérifiées les permissions ?
A: `ProjectManager::userCanEdit/userCanView/userCanManage` — appelées par les handlers avant toute modification.

Q: Comment sont envoyées les notifications clients ?
A: `ClientRegistry` garde la liste des `ClientConnection*` par projet ; handlers appellent `getClientsForProject()` puis `client.send()`.

Q: Quelle est la cadence de sauvegarde ?
A: 30 secondes (constante `SAVE_INTERVAL` dans `ProjectManager.cpp`).

Q: Où regarder pour les performances du pixel sync ?
A: `ProjectManager::pixelCacheByProject`, fonctions `paint*ToCache()`, `applyDrawCommands()`, `updatePixelDiff()`.

## 8. Commandes utiles pour les profs / pour tester
- Build (dep. système) : ouvrir un terminal dans `build/` et exécuter `make` (Linux/WSL attendu)
- Tester local : lancer `server/main` puis `client/main` (ou deux instances de client) et créer/joiner un projet.

## 9. Fichiers importants (chemin relatif)
- `src/server/handler/PixelUpdateHandler.cpp` — broadcast & validation
- `src/server/manager/ProjectManager.cpp` — cache pixel, save logic
- `src/server/state/ServerState.*` — load/save JSON
- `src/server/handler/ClientRegistry.*` — gestion connexions actives
- `src/client/gameSFML/*` — rendu et brushes
- `src/common/model/*` — structures `Project`, `User`, `Pixel`

---

Si tu veux, je peux :
- Générer un fichier plus détaillé par dossier (ex : `doc/server_detail.md`) avec extractions de signatures exactes
- Produire une version PDF/markdown prête à rendre aux profs
- Ajouter un petit index par question probable (Q/A) prêt à imprimer

Dis-moi la suite souhaitée.