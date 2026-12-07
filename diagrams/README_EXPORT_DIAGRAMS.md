Fichiers Mermaid créés

- `diagrams/server_architecture.mmd` — diagramme de classes détaillé (dispatcher, handlers, managers, state, registry, models).
- `diagrams/project_invite_flow.mmd` — diagramme centré sur le flux d'invite (génération, consommation, persistance).

Comment prévisualiser rapidement (VS Code)

1. Installer l'extension "Markdown Preview Mermaid Support" ou "vscode-mermaid-preview".
2. Ouvrir le fichier `.mmd` dans VS Code.
3. Clic droit → "Open Preview" ou utiliser la commande "Preview Mermaid".
4. Depuis la preview, exporter en PNG/SVG si l'extension le propose.

Export via mermaid-cli (ligne de commande)

Prérequis : Node.js + npm

```bash
npm install -g @mermaid-js/mermaid-cli
# exporter en SVG
mmdc -i "diagrams/server_architecture.mmd" -o "diagrams/server_architecture.svg"
# exporter en PNG (ex: largeur 1600px)
mmdc -i "diagrams/server_architecture.mmd" -o "diagrams/server_architecture.png" -w 1600 -b transparent
```

Ouverture/Édition en ligne (si vous préférez)

- Coller le contenu du `.mmd` dans https://mermaid.live pour prévisualiser et exporter en PNG/SVG.

Bullets prêts à coller sous chaque diagramme (PowerPoint)

- Architecture serveur (3 bullets):
  - `MessageDispatcher` route les messages entrants vers les Handlers (Project/User).
  - `ProjectManager` contient la logique métier (invite codes, roles); `ServerState` persiste `projects/` et `users.json`.
  - `ClientRegistry` gère les connexions actives et diffuse les notifications aux clients.

- Flux projet/invite (3 bullets):
  - Génération : l'owner demande `regenerateInviteCode()` → nouvelle clé créée et sauvegardée via `saveProjectSingle()`.
  - Joindre : client envoie code → `joinProjectByInviteCode()` ajoute le membre puis invalide/regénère le code (usage unique).
  - Notifications : après modification, `ClientRegistry` notifie les membres du projet pour mise à jour UI.

Si vous voulez, je peux maintenant :
- Générer les PNG/SVG dans le workspace (si vous autorisez l'exécution de commandes) — je peux lancer `mmdc` ici.
- Ou insérer les images directement dans `projet_info.pptx` si vous voulez que je modifie le PPTX (je peux éditer le fichier PPTX en ajoutant les images).  

Dites-moi la prochaine action souhaitée.