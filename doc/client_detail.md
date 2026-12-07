# Client — Documentation détaillée (préparation orale/examen)

But: donner une compréhension globale ET fine du client, pour répondre aux questions de logique, d'implémentation, et de comparaison entre classes.

---

## 1) Architecture client: vue d'ensemble

Le client suit une architecture Qt (UI + signaux/slots) avec un moteur de rendu SFML intégré via `QSFMLCanvas`.

- Entrée: `src/client/main.cpp`
- Contrôleur racine: `src/client/controllers/AppController.*`
- Etat applicatif + réseau: `src/client/models/AppState.*` et `src/client/models/NetworkClient.*`
- Rendu et outils: `src/client/gameSFML/*` + `src/client/views/MainViewWidget.*`
- Synchronisation asynchrone: `src/client/sync/SyncManager.*`

### Chaîne de responsabilité principale
`MainWindow / ProjectWindow` -> `Controllers` -> `AppState` -> `ClientConnection` -> serveur

### Pourquoi ce design
- UI Qt reste réactive (pas de blocage dans les widgets)
- logique métier centralisée dans `AppState`
- synchro des dessins batchée par `SyncManager`
- rendu SFML découplé de la fenêtre principale Qt

---

## 2) Démarrage et cycle de vie

## 2.1 `main.cpp`
- Crée `QApplication`
- Instancie `AppController`
- Appelle `controller.start()`
- Entre dans `app.exec()`

Sous Linux: fixe `QT_QPA_PLATFORM=xcb` + `XInitThreads()` pour éviter erreurs X11 multi-thread.

## 2.2 `AppController`
`AppController` est l'orchestrateur du client:

1. crée `AppState("127.0.0.1", 8080)`
2. `initWindow()`:
   - construit `LoginView`, `RegisterView`, `ProjManagerView`, `ProjSettingsView`
   - instancie `MainWindow`
   - instancie `LoginController`, `RegisterController`, `ProjManagerController`
   - connecte `openProjectEditorRequested` pour basculer vers l'éditeur
3. `initGame()`:
   - crée `Map`, `MainViewWidget`, `MinimapViewWidget`, `HudView`
   - crée `ProjectWindow`
   - crée `HudController`
   - connecte tous les signaux du jeu (outils, navigation, chat, retour menu)

### Logique de transition menu -> éditeur
Quand `ProjManagerController` émet `openProjectEditorRequested`:
- `m_mainView->loadProjectState(m_state->getCurrentProjectState())`
- cache `MainWindow`
- montre `ProjectWindow`

### Logique de sortie éditeur -> menu
Quand `backToMenuRequested`:
- `MainViewWidget::saveBeforeLeavingProject()`
- `AppState::leaveProject()`
- hide éditeur, show menu, puis `reloadFeed()`

---

## 3) Etat global et réseau

## 3.1 `AppState` (coeur métier client)
`AppState` centralise:
- session utilisateur (`m_accountId`)
- projet courant (`m_currentProjectId`, rôle, permissions)
- état projet local (`m_currentProjectState`)
- locks de couches (`m_lockedLayers`, `m_externalLockedLayers`)
- accès réseau via `ClientConnection`

Un mutex (`m_networkMutex`) protège les appels réseau synchrones.

### Méthodes structurantes
- Auth:
  - `authentification(credential)`
  - `registerAccount(credential)`
- Projet:
  - `createProject`, `openProject`, `joinProjectByInviteCode`, `leaveProject`
  - `listProjects`, `renameProject`
  - `listProjectMembers`, `setProjectMemberRole`
  - `generateProjectInviteCode`
- Sync:
  - `sendProjectState(projectState, waitForAck)` (full state)
  - `sendDrawCommands(layerId, drawBatch, waitForAck)`
  - `sendPixelDiff(layerId, diff, waitForAck)`
  - `pollBroadcastMessage(outMessage)`
- Layer lock:
  - `lockLayer`, `unlockLayer`, `isLayerLockedByMe`, `isLayerLocked`
- Chat:
  - `sendChatMessage`, `getChatHistory`

### `applyProjectResponse(payload)`
Cette méthode normalise la réponse serveur et met à jour:
- rôle (`role`)
- permissions (`can_edit`, `can_manage`)
- `project.id`, `invite_code`, `project.state`

Important: elle supporte des variantes de clés (`invite_code` et `inviteCode`).

### Logique permissions
Le client bloque localement certaines actions via:
- `m_canEditCurrentProject`
- `m_canManageCurrentProject`

Mais le serveur reste l'autorité finale (double validation côté serveur).

## 3.2 `ClientConnection` (`NetworkClient`)
`ClientConnection` gère le socket TCP:
- `sendMessage(Message)` envoie JSON ligne par ligne (`\n`)
- `getResponse()` lit de façon bloquante jusqu'à une réponse non-broadcast
- `tryGetBroadcast(outMessage)` lit non-bloquant les broadcasts en attente

### Mécanisme clé: séparation response/broadcast
Le client distingue:
- réponses requête/réponse (stockées dans `queuedResponses`)
- broadcasts serveur (stockés dans `queuedBroadcasts`)

Critique pour éviter qu'un broadcast soit confondu avec la réponse d'une requête synchrone.

---

## 4) Contrôleurs UI: responsabilités et logique

## 4.1 `LoginController`
- lit identifiants via `LoginView::getCredentials()`
- appelle `AppState::authentification`
- en cas succès: callback optionnel + navigation vers project manager

## 4.2 `RegisterController`
- lit identifiants via `RegisterView`
- appelle `AppState::registerAccount`
- en cas succès: navigation vers project manager

## 4.3 `ProjManagerController`
Responsable de l'écran gestion des projets:
- `reloadFeed()`
- `createMap()`
- `joinMap()` (invite code)
- `importMap()` (`.cmf`)
- `openProjectFromFeed(projectId)`
- `showMapSettings(project)` (membres, rôles, rename)
- `generateInviteCode()`
- `logout()`

### Logique intéressante
- `reloadFeed()` trie les projets: ceux possédés par l'utilisateur sont affichés en tête
- `importMap()`:
  1. lit JSON d'un fichier `.cmf`
  2. crée un projet
  3. pousse l'état importé via `sendProjectState(..., true)`
- `showMapSettings()`:
  - récupère membres (`PROJECT_MEMBERS`)
  - applique changements de rôle (`PROJECT_ROLE_SET`)

## 4.4 `HudController`
Pont entre widgets HUD et actions de l'éditeur (`MainViewWidget`, `Map`, `AppState`):
- outils: brush, eraser, sprite, selection, autofill, decalage
- options outils: taille, couleur, forme, seed, sprites
- couches: ajout, sélection, move, lock/unlock, visibilité, rename
- chat: envoi + affichage historique
- import/export projet/sprite
- permissions UI (`applyPermissions`) selon `canEditProject`

### Détail logique lock/visibilité
- dans `refreshLayersMenu()`, chaque ligne de couche est reconstruite avec boutons:
  - rename
  - visibilité (icône oeil)
  - lock/unlock
- si couche verrouillée par autre utilisateur:
  - bouton lock désactivé
  - renommage/visibilité désactivés
  - style texte grisé

---

## 5) `MainViewWidget`: coeur éditeur + orchestration runtime

`MainViewWidget` hérite de `QSFMLCanvas`. Il est la couche runtime qui combine:
- rendu SFML
- outils de dessin
- interaction souris/clavier
- synchronisation réseau

### Dépendances internes
- `Map& _map`
- outils: `PixelBrush`, `Eraser`, `ObjectBrush`, `SelectionTool`, `DecalageTool`, `AutoFillTool`
- `ToolManager`
- `SyncManager`
- `AppState* _state`

### Responsabilités
- traiter les signaux d'entrée (onDraw, onErase, onMouseMove...)
- manipuler la map localement
- déclencher sync (`requestProjectSync`, `syncProjectState`)
- recevoir broadcasts serveur (`processIncomingServerUpdates`, `applyBroadcastMessage`)
- charger/sauver état projet (`loadProjectState`, `saveBeforeLeavingProject`)

### Deux types de synchronisation (important oral)
1. Full project sync (objets/meta/layers): JSON complet ou delta, debounced via timer
2. Pixel sync optimisée:
   - draw commands (brush)
   - pixel diffs (eraser/fallback)

---

## 6) `SyncManager`: batching asynchrone côté client

`SyncManager` est un worker thread qui évite d'envoyer chaque micro-événement immédiatement.

### Que met-il en file
- `_pendingDraws[layerId]`: commandes de dessin ordonnées
- `_pendingPixels[layerId]`: pixels indexés par position (dernier état gagne)
- `_latestProjectState`: seulement le dernier state complet

### Pourquoi c'est performant
- coalescing de mises à jour:
  - mêmes pixels écrasent les anciens dans la map de pending
  - draw commands gardent l'ordre
- batching avec `SEND_INTERVAL=15ms`
- chunking réseau:
  - `MAX_DRAW_COMMANDS_PER_MESSAGE=250`
  - `MAX_PIXELS_PER_MESSAGE=1000`

### Comportement d'arrêt
`flushAndStop()`:
- arrête acceptation jobs
- demande stop worker
- join thread

En cas d'échec d'envoi:
- requeue du batch
- retry après `RETRY_INTERVAL=50ms`

---

## 7) `Map` et couches (`gameSFML`)

`Map` encapsule:
- dimensions (`width`, `height`)
- pile ordonnée de layers (`_layers`)
- layer courant (`currentLayerIndex`)
- rendu complet et export image

Méthodes clés:
- `addPixelLayer`, `addObjectLayer`
- `setCurrentLayer`, `moveLayer`, `removeLayer`
- `render(...)`
- `exportToImage()`

### Modèle couche
- `Layer` abstraite
- `PixelLayer` pour pixels
- `ObjectLayer` pour sprites/objets

---

## 8) Flux complets (de bout en bout)

## 8.1 Connexion utilisateur
1. UI login -> `LoginController::login()`
2. `AppState::authentification()`
3. `ClientConnection::sendMessage(AUTH_LOGIN)`
4. `getResponse()` -> `AUTH_OK`
5. navigation vers gestionnaire de projets

## 8.2 Ouvrir un projet
1. clic projet -> `ProjManagerController::openProjectFromFeed(id)`
2. `AppState::openProject(id)` -> `PROJECT_OPEN`
3. `applyProjectResponse()` met rôle/permissions/state
4. signal `openProjectEditorRequested`
5. `MainViewWidget::loadProjectState(...)`

## 8.3 Dessin temps réel (brush)
1. événements souris -> `MainViewWidget`
2. `PixelBrush` produit draw commands
3. `SyncManager::enqueueDrawCommands(layerId, commands)`
4. worker -> `AppState::sendDrawCommands(...)`
5. serveur broadcast -> client reçoit via `tryGetBroadcast`
6. `MainViewWidget::applyBroadcast...`

## 8.4 Lock de couche
1. HUD lock button -> `AppState::lockLayer(layerId)`
2. serveur répond `LAYER_LOCK_OK`
3. client marque couche dans `m_lockedLayers`
4. menu couches se rafraîchit (état lock + droits)

---

## 9) Logique similaire entre classes: comment répondre au prof

Question typique: "Ces deux classes ont-elles la même logique ?"

### Méthode d'analyse recommandée
Comparer:
1. responsabilité (UI, orchestration, métier, transport)
2. données mutées
3. dépendances appelées
4. invariants gérés

### Cas concrets

## 9.1 `LoginController` vs `RegisterController`
- Similaire:
  - ce sont des contrôleurs minces (thin controllers)
  - lisent credentials, appellent `AppState`, naviguent
- Différent:
  - protocoles (`AUTH_LOGIN` vs `AUTH_REGISTER`)
  - enchaînement de navigation selon cas

Conclusion: même pattern architectural, logique métier différente.

## 9.2 `ProjManagerController` vs `HudController`
- Similaire:
  - traduisent événements UI en appels applicatifs
- Différent:
  - `ProjManagerController`: cycle de vie projet (create/open/join/settings)
  - `HudController`: opérations dans l'éditeur (outils, layers, chat, export)

Conclusion: logique différente, pas de duplication métier.

## 9.3 `AppState` vs `SyncManager`
- Similaire:
  - tous deux liés à la synchro réseau
- Différent:
  - `AppState`: API synchrones de haut niveau (auth, projet, chat, lock)
  - `SyncManager`: moteur de batching asynchrone (thread, files, retry)

Conclusion: complémentaires, pas redondants.

## 9.4 `MainViewWidget` vs `HudController`
- Similaire:
  - manipulent outils et map
- Différent:
  - `HudController`: intention UI (boutons, widgets, permissions visuelles)
  - `MainViewWidget`: logique d'édition/rendu/sync runtime

Conclusion: séparation nette View-Controller-runtime.

---

## 10) Questions orales probables + réponses courtes

Q: Pourquoi `AppState` a un mutex réseau ?
R: pour sérialiser les requêtes sync et éviter courses entre actions UI concurrentes.

Q: Comment évitez-vous qu'un broadcast soit lu comme réponse de requête ?
R: `NetworkClient` sépare `queuedBroadcasts` et `queuedResponses`; `getResponse()` ignore les broadcasts et les met dans la queue dédiée.

Q: Pourquoi un `SyncManager` threadé ?
R: pour batcher les updates et garder l'UI fluide pendant dessin intensif.

Q: Pourquoi deux mécanismes (draw commands + pixel diff) ?
R: draw commands sont compacts et ordonnés pour brush; pixel diff utile pour eraser/fallback.

Q: Où sont appliquées les permissions client ?
R: UI (`HudController::applyPermissions`) + checks dans `AppState` (`canEdit`). Le serveur revalide toujours.

Q: Que se passe-t-il en quittant un projet ?
R: sauvegarde locale/sync finale (`saveBeforeLeavingProject`), `leaveProject`, purge broadcasts, retour menu.

---

## 11) Points forts et risques

Points forts:
- architecture modulaire (controllers / state / view / sync)
- UI réactive (batching + async)
- séparation broadcast/réponse robuste
- permission handling cohérent

Risques/axes d'amélioration:
- certains contrôleurs restent volumineux (ex: `HudController`)
- conventions de nommage parfois mixtes FR/EN
- mieux factoriser certaines validations répétitives côté UI

---

## 12) Fichiers à montrer pendant l'oral (ordre conseillé)
1. `src/client/controllers/AppController.cpp`
2. `src/client/models/AppState.cpp`
3. `src/client/models/NetworkClient.cpp`
4. `src/client/sync/SyncManager.cpp`
5. `src/client/views/MainViewWidget.hpp`
6. `src/client/controllers/HudController.cpp`

---

## 13) Mini script de démonstration live
1. login
2. open project
3. lock une couche
4. dessiner en brush
5. envoyer chat
6. export en `.cmf`

Ce scénario couvre 80% des questions techniques (auth, permissions, sync, chat, export).
