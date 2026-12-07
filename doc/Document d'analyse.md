# Document d’analyse

## Gestion des utilisateurs et des permissions
- Authentification : Création de compte (Login/Mot de passe) ou connexion à un compte existant.
- Lister les projets : Afficher la liste de tous les projets hébergés sur une machine aux utilisateurs.
- Rôles et permissions :  
  - Administrateur : Peut tout faire (suppression de projet, la gestion des rôles, etc.).  
  - Éditeur : Peut modifier la carte.  
  - Spectateur : Peut voir la carte et le chat uniquement.
- Notifications : Système de notifications pour les événements majeurs (connexion, déconnexion, création/suppression/verrouillage de calque, etc.).
- Administration des rôles : Les utilisateurs qui vont rejoindre un projet auront un rôle par défaut. L’administrateur du projet pourra changer les rôles des utilisateurs à tout moment via un menu.

## Affichage de la carte
- Ouverture d’une fenêtre : Via le framework donné dans la spécification de référence.
- Création de carte : Création d’une carte vierge avec des dimensions fixes (en mètres) et non modifiables par la suite.
- Affichage d’éléments sur le canvas : Dans un premier temps, récupérer la liste des éléments visibles depuis la position actuelle. Ensuite les imprimer sur le canvas.
- Caméra : Les utilisateurs utilisent les touches ZQSD et les flèches pour se déplacer librement sur la carte. L’utilisation de la molette sert à zoomer et dézoomer.
- HUD : Affichage de l’échelle en mètres, de la minimap, du chat, liste des participants avec l’option des rôles pour l’admin et des notifications.
- Déconnexion à la fermeture : Bien déconnecter correctement l’utilisateur lorsqu’il ferme la fenêtre.

## Outils d’édition et calques
- Calques (verrouillage) : Principe de calques pour organiser les éléments. Un utilisateur peut verrouiller un calque. Lorsque celui-ci est verrouillé, seul cet utilisateur peut travailler dessus. Deux types de calques sont disponibles : les calques à dessin libre et les calques à objets.
- Ajout d’éléments : Possibilité d’ajouter des images depuis les fichiers locaux en tant qu’objets. Des images sont par défaut déjà disponibles dans le logiciel.
- Objets : Les objets peuvent être déplacés, pivotés et redimensionnés. L’opacité peut aussi être modifiée.
- Superposition d’objets : Superposition sur un même calque possible. Par défaut, le dernier élément sera le plus haut.
- Outil brosse : Dessin libre sur un calque spécial. Pinceau de taille et forme (rond, carré) variables.
- Brosse à objets : Possibilité de placer des objets à la suite grâce à une brosse semblable à la brosse standard à intervalle régulier.
- Outil gomme : Permet d’effacer les dessins faits avec l’outil brosse et permet de supprimer les objets.
- Sélection multiple : Sélection de plusieurs objets pour pouvoir modifier leurs paramètres simultanément (position, rotation, taille et opacité).
- Sélection de zone : Outil permettant de remplir une zone sélectionnée avec certains objets. Possibilité de modifier la densité et la taille des objets.
- Copier/coller : Possibilité de copier et coller des objets (CTRL+C / CTRL+V). Fonctionne avec la sélection multiple.
- Annulation : Possibilité d’annuler les dernières actions (CTRL+Z) tant que l’objet n’a pas été modifié par un autre utilisateur (cfr historique de modification).
- Gestion de conflit lors de la modification d’un même élément par plusieurs utilisateurs : Si un autre utilisateur essaie de modifier un élément qui est déjà sélectionné par un premier utilisateur, cela va envoyer une notification à tous les utilisateurs que cet élément est déjà sélectionné.

## Historique de modification
- Enregistrer les modifications : Garder en mémoire du serveur un stack de toutes les modifications effectuées.
- Obtenir dernière modification : “Pop” est le dernier élément qui a été ajouté dans la liste et annule la modification.
- Changement “d’ownership” d’un objet : Lorsqu’un utilisateur “A” effectue une modification sur un élément, qui est ensuite modifié (déplacé par exemple) par un utilisateur “B”, alors l’utilisateur “A” ne pourra plus modifier cet objet tant qu’il n’effectue pas de modification dessus.

## Communication
- Envoyer un message : Envoyer un message au serveur. Celui-ci devra l’entrer dans une base de données avec le nom de l’utilisateur qui l’a envoyé.
- Recevoir les messages : À chaque envoi de message, le serveur va envoyer une requête à tous les utilisateurs connectés avec les infos du message.
- Recevoir les messages à la connexion : À la connexion, recevoir tout l’historique des messages envoyés du projet.