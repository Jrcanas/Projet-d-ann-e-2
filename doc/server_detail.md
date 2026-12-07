# Server — Documentation détaillée (pour examen)

But: document de référence pour les profs — explique chaque composant serveur, la logique métier, les fonctions clés, les flux, et fournit des exemples de payloads et réponses attendues.

---

## 1. Rappel architecture (emplacements)
- `src/server/dispatcher/MessageDispatcher.*` : routage central des messages
- `src/server/handler/*` : handlers (ConnectHandler, ProjectHandler, LayerHandler, PixelUpdateHandler, SpriteHandler, ChatHandler, etc.)
- `src/server/manager/*` : managers métier (ProjectManager, UserManager, ChatManager)
- `src/server/state/ServerState.*` : persistance JSON
- `src/server/net/*` : `ClientConnection`, `Server` (I/O non bloquante)
- `src/server/handler/ClientRegistry.*` : singleton de gestion des connexions actives par projet

---

## 2. Contrats et conventions
- Message struct (commun au client/serveur) : `Message { string type; int request_id; nlohmann::json payload; }` (voir `src/common/message/Message.hpp`).
- Protocol types : définis dans `src/common/Protocol/MessageTypes.hpp` (ex: `Protocol::PIXEL_UPDATE`).
- Handlers : signature `void handle(const Message& message, ClientConnection& client)`.
- Managers : fonctions métiers exposées aux handlers. Managers manipulent modèles `Project`, `User`, etc.

---

## 3. Détail par composant (code + logique)

### 3.1 `MessageDispatcher` (fichier: `src/server/dispatcher/MessageDispatcher.cpp`)
- Constructeur instancie handlers en `MessageDispatcher::MessageDispatcher(UserManager& um, ProjectManager& pm, ChatManager& cm)`.
- `dispatch(const std::string& rawMessage, ClientConnection& client)` :
  - Parse la chaîne -> `Message message = parseMessage(rawMessage)`
  - Route d'abord `Protocol::PIXEL_UPDATE` vers `pixelUpdateHandler.handle()` (pour performance)
  - Route ensuite types AUTH -> `ConnectHandler`
  - Route PROJECT_* -> `ProjectHandler`
  - Route LAYER_* -> `LayerHandler`
  - Route SPRITE_IMPORT -> `SpriteHandler`
  - Route CHAT_* -> `ChatHandler`
- Logique importante : dispatcher est synchrone dans le thread du serveur poll-loop ; ne fait pas d'I/O bloquant lui-même, les handlers s'occupent d'opérations rapides.

Extrait utile :
```cpp
if (type == Protocol::PIXEL_UPDATE) {
    pixelUpdateHandler.handle(message, client);
    return;
}
```

### 3.2 `PixelUpdateHandler` (fichiers: `src/server/handler/PixelUpdateHandler.cpp/hpp`)
- Rôle : validation des `PIXEL_UPDATE`, mise à jour du cache RAM via `ProjectManager`, broadcast aux autres clients.
- Comportement détaillé (`handle`):
  1. Vérifie `project_id` dans `message.payload`.
  2. Vérifie `client.isAuthenticated()` et `projectManager.userCanEdit(projectId, userId)`.
  3. Si `message.payload` contient `project` (full sync) -> appelle `projectManager.updateProjectState(projectId, payload, userId)` puis broadcast.
  4. Si `draw_commands` présent -> vérifie lock de layer, appelle `projectManager.applyDrawCommands(projectId, layerId, draw_commands, requireAck)` puis broadcast.
  5. Sinon si `pixels` (pixel diff) -> `projectManager.updatePixelDiff(projectId, layerId, pixels, requireAck)` puis broadcast.

- `require_ack` : bool facultatif dans payload; si vrai on renvoie `PROJECT_OK` / `PROJECT_ERROR` en réponse.

- `broadcastUpdate()` :
  - Récupère la liste `otherClients = ClientRegistry::getInstance().getClientsForProject(projectId, &sender)`
  - Marque `payload["is_broadcast"] = true` pour que clients distinguent
  - Sérialise et `client->send(serialized)` pour chacun ; si `send` fail, `ClientRegistry::unregisterClient()`.

Payload d'exemple (`draw_commands`):
```json
{
  "type": "PIXEL_UPDATE",
  "request_id": 42,
  "payload": {
    "project_id": 1,
    "layer_id": 0,
    "draw_commands": [ ... ],
    "require_ack": false
  }
}
```

Points à expliquer aux profs : montrez `handle()` et `broadcastUpdate()` (fichiers cités). Expliquez pourquoi on exclut l'émetteur du broadcast.

### 3.3 `ProjectManager` (fichiers: `src/server/manager/ProjectManager.hpp/cpp`)
- Rôle central : logique métier des projets, cache pixel RAM, gestion des locks, sauvegarde.

Structure de cache :
```text
pixelCacheByProject : unordered_map<ProjectID, ProjectPixelCache>
ProjectPixelCache : unordered_map<LayerID, LayerPixelCache>
LayerPixelCache : unordered_map<PixelKey, CachedPixel>
CachedPixel : { uint8_t r,g,b,a }
PixelKey : uint64_t = makePixelKey(x,y)
```
- Fonctions clés (à montrer) :
  - `applyDrawCommands(ProjectID, LayerID, const json& drawCommands, bool forceSave)` : convertit draw commands -> pixels -> écrit dans cache
  - `updatePixelDiff(ProjectID, LayerID, const json& pixels, bool forceSave)` : applique diffs reçus
  - `maybeSaveProjectsWithCache(bool forceSave)` : flush périodique si `now - lastSaveTime >= SAVE_INTERVAL` (30 s)
  - `saveProjectsWithCache()` / `writeAllCachesIntoProjects()` : convertit cache -> project.state JSON et appelle `ServerState::saveProjects()`
  - `lockLayer` / `unlockLayer` / `isLayerLocked` / `isLayerLockedBy`

Logique métier importante :
- `applyDrawCommands` applique l'algorithme de rasterisation côté serveur (paintSegmentToCache, paintSquareSegmentToCache, etc.). Le serveur ne dépend pas d'un rendu GPU pour valider/convertir draw commands.
- `maybeSaveProjectsWithCache` évite I/O constant : il est appelé après updates, mais n'écrit sur disque que toutes les 30s sauf `forceSave`.

Risques/conseils :
- `projects` et `pixelCacheByProject` sont modifiés sans mutex global. Le serveur est conçu en poll-loop ; si vous introduisez threads supplémentaires, ajouter des mutex (ou redesign via actors).

### 3.4 `ClientRegistry` (fichiers: `src/server/handler/ClientRegistry.hpp/cpp`)
- Pattern singleton `ClientRegistry::getInstance()`.
- Protège `activeClients` par `std::mutex registryMutex`.
- `registerClient(projectId, client)` ajoute le client au vecteur; `unregisterClient(...)` l'enlève.
- `getClientsForProject(projectId, excludeClient)` retourne une copie du vecteur (exclusion du sender) — garanti thread-safe via mutex.

Pourquoi important : centralise l'envoi de broadcast sans que chaque handler gère la liste.

### 3.5 `ServerState` (fichiers: `src/server/state/ServerState.*`)
- API simple : `loadUsers()`, `saveUsers()`, `loadProjects()`, `saveProjects()`, `saveProject()`, `loadChatHistory()`, `saveChatHistory()`.
- Paths : `data/users.json`, `data/projects/*`, `data/chat/*`.
- `parseProjectJson()` convertit JSON -> `Project` struct.

Conseil d'entretien : montre `saveProject(Project)` et explique format JSON (champs `id`, `ownerId`, `inviteCode`, `state` contenant layers, etc.).

### 3.6 Autres handlers et managers (résumé rapide)
- `ConnectHandler` : auth (register/login/logout), met à jour `ClientRegistry` lors du join/leave.
- `LayerHandler` : lock/unlock → appelle `ProjectManager::lockLayer/unlockLayer` puis broadcast lock state.
- `ChatHandler` : stocke/retrieves history via `ChatManager` → `ServerState`.
- `SpriteHandler` : base64 -> file save, renvoie l'URL dans project assets.

---

## 4. Logique partagée et duplications (comment prouver si deux classes font la même chose)
Pour prouver ou réfuter une duplication :
1. Compare les structures de données modifiées (ex : `Project` vs `_lockedLayers`).
2. Compare les managers appelés : si A et B appellent exactement les mêmes méthodes manager dans le même ordre, logique similaire.
3. Rechercher code identique (ou très similaire) dans `*.cpp` (utilisez `grep`/`rg`).

Exemples concrets :
- `ProjectHandler` et `LayerHandler` appellent tous deux `ProjectManager` mais pour des opérations différentes :
  - `ProjectHandler` → create/join/roles/metadata
  - `LayerHandler` → lock/unlock + broadcasts
  Donc responsabilité différente (pas dupliqué), mais partage d'un point d'accès (`ProjectManager`).

- Si deux handlers effectuent les mêmes validations + les mêmes modifications au même endroit, proposer de factoriser en méthode `ProjectManager::performX()`.

---

## 5. Exemples et scripts de test rapides
- Build (Linux/WSL attendu) :
```bash
cd build
make
```
- Lancer serveur :
```bash
./server/main
```
- Lancer deux clients (ou la même app 2x), créer/join projet, dessiner → observer broadcasts.

Test manuel pour profs :
- Exemple `PIXEL_UPDATE` (draw commands) envoyé par le client :
```json
{
  "type": "PIXEL_UPDATE",
  "request_id": 1,
  "payload": {
    "project_id": 1,
    "layer_id": 0,
    "draw_commands": [ {"x1":10, "y1":10, "x2":12, "y2":12, "radius":2, "color":{...}} ],
    "require_ack": true
  }
}
```
- Attendu : `PixelUpdateHandler::handle()` valide userCanEdit -> `ProjectManager::applyDrawCommands()` -> renvoie `PROJECT_OK` et appelle `broadcastUpdate()`.

---

## 6. Q/A approfondie (prêtes à l'oral)
Q: "Que se passe-t-il si un client envoie un draw sur une couche verrouillée ?"
- R: `PixelUpdateHandler` vérifie `projectManager.isLayerLocked(projectId, layerId)` et `isLayerLockedBy(...)`. Si lock par un autre user → renvoie `PROJECT_ERROR` si `require_ack` true; sinon ignore.

Q: "Comment évitez-vous d'envoyer le broadcast au client qui a initié l'action ?"
- R: `ClientRegistry::getClientsForProject(projectId, &sender)` exclut explicitement le `sender`.

Q: "Quels verrous ou mutex existent côté serveur ?"
- R: `ClientRegistry` possède un `std::mutex registryMutex`. D'autres collections (projects, pixelCacheByProject) ne sont pas globalement mutexed — attention si threading ajouté.

Q: "Comment prouver que deux classes partagent la logique ?"
- R: montrez le code (diff/grep) et la séquence d'appel sur les mêmes méthodes manager. Si identique, proposer refactor.

---

## 7. Checklist pour l'oral (à imprimer)
- Ouvrir `src/server/handler/PixelUpdateHandler.cpp` (expliquez `handle` + `broadcastUpdate`).
- Ouvrir `src/server/manager/ProjectManager.cpp` (montrez `applyDrawCommands`, `maybeSaveProjectsWithCache`).
- Ouvrir `src/server/handler/ClientRegistry.hpp` (expliquez thread-safety for broadcasts).
- Avoir en tête : SAVE_INTERVAL = 30s, pattern singleton pour registry, handlers délèguent aux managers.

---

Fichier créé pour examen: `doc/server_detail.md`.

Souhaites-tu :
- une version PDF imprimable de ce fichier ?
- que j'ajoute des extraits de code exacts (copier-coller lignes) pour chaque méthode clé ?
- que je crée une fiche A4 "Q/A rapides" pour chaque membre de l'équipe ?
