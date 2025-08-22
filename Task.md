# Application de Gestion Logistique — Livraison

## Description

Cette application desktop, développée en C++/Qt et connectée à une base Oracle 11g, permet de gérer les opérations logistiques d'une entreprise de livraison : gestion des clients, des commandes, et suivi opérationnel.  
Le projet est structuré autour de deux modules principaux : **Clients** et **Commandes**, qui sont reliés de façon relationnelle.

---

## Modèle de Données

### 1. Tables et Relations

#### Table: `CLIENT`

- **ID_CLIENT** (_int, PK, auto-incrément_)
- **NOM** (_varchar2(50)_)
- **PRENOM** (_varchar2(50)_)
- **ADRESSE** (_varchar2(100)_)
- **TELEPHONE** (_varchar2(20)_)
- **EMAIL** (_varchar2(100)_)

#### Table: `COMMANDE`

- **ID_COMMANDE** (_int, PK, auto-incrément_)
- **ID_CLIENT** (_int, FK → CLIENT.ID_CLIENT_)
- **DATE_COMMANDE** (_date_)
- **ADRESSE_LIVRAISON** (_varchar2(100)_)
- **STATUT** (_varchar2(30)_)
- **MONTANT** (_number(10,2)_)

#### Séquences Oracle

- `SEQ_CLIENT` : pour l’auto-incrément de `ID_CLIENT`
- `SEQ_COMMANDE` : pour l’auto-incrément de `ID_COMMANDE`

#### Relation

- **Un client peut avoir plusieurs commandes** (`CLIENT 1,N COMMANDE`)
- **Chaque commande appartient à un seul client**

---

## Fonctions et Opérations

### A. CRUD (Create, Read, Update, Delete)

#### Pour les Clients

- **Ajouter** un client (formulaire de saisie)
- **Modifier** les informations d’un client (formulaire d’édition)
- **Supprimer** un client
- **Consulter** la liste des clients

#### Pour les Commandes

- **Créer** une commande pour un client sélectionné
- **Mettre à jour** une commande (statut, infos livraison, etc.)
- **Supprimer** une commande
- **Afficher** les commandes (toutes ou par client)

---

## Fonctions Avancées

### Opérations de Tri et Recherche

- **Tri des clients** selon au moins 3 critères :

  - Nom
  - Ville/adresse
  - Nombre de commandes

- **Recherche des commandes** selon :
  - Plage de date (date début/fin)
  - Statut ("en attente", "livré", etc.)
  - Montant (minimum/maximum)

### Importation Excel

- **Importer une liste de clients depuis un fichier Excel** (.xlsx ou .csv) :
  - Lecture automatique des colonnes (Nom, Prénom, Adresse, Téléphone, Email)
  - Création automatique des clients correspondants en base de données

---

## Interfaces Utilisateur

### Clients

- **Formulaire d’ajout** d’un client
- **Formulaire de modification**
- **Grille/liste** des clients (avec pagination & tri)
- **Recherche par nom, adresse ou téléphone**

### Commandes

- **Formulaire d’ajout/modification** de commande avec :
  - Sélection du client
  - Choix de la date, adresse de livraison, statut, montant
- **Table des commandes** (avec filtres par client, date, statut, montant)
- **Action de suppression/édition par ligne**

---
- **Gestion des droits utilisateurs** (Admin, livreur, gestionnaire) _(optionnel/envisagé)_

---

## Notes techniques

- Les ID auto-incrémentés sont gérés via SEQUENCE.
-

---

## Auteurs

- [Sarra]

---
