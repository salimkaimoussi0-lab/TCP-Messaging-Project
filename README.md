# 📡 Système de Messagerie Instantanée TCP Multi-Client


> **Projet académique de Programmation Système & Réseau** > Développement d'une architecture client-serveur robuste en C, simulant un chat en temps réel avec gestion de la concurrence.

---

##  Présentation
Ce projet implémente un serveur de messagerie complet capable de gérer plusieurs clients simultanément via des **Sockets TCP** et la bibliothèque **Pthread**. 

Contrairement aux solutions haut niveau, ce projet explore les fondations des communications réseaux : gestion manuelle de la mémoire, synchronisation des threads (Mutex) et implémenation d'un protocole d'application personnalisé.

## 🛠️ Compétences Techniques Mises en Œuvre

### 1. Programmation Réseau (Bas Niveau)
* Utilisation des appels systèmes UNIX (`socket`, `bind`, `listen`, `accept`).
* Architecture **Client-Serveur** robuste.
* Résolution d'adresses et **Reverse DNS**.

### 2. Programmation Concurrente & Systèmes
* **Multi-threading** : Chaque client est géré par un thread dédié (POSIX Threads).
* **Synchronisation** : Utilisation de **Mutex** (`pthread_mutex`) pour protéger les ressources partagées (liste des clients, logs) et éviter les *Race Conditions*.

### 3. Algorithmique & Structures de Données
* Gestion dynamique des connexions actives via des **listes chaînées** personnalisées.
* Manipulation avancée de pointeurs et gestion rigoureuse de la mémoire (`malloc`/`free`) pour éviter les fuites.

---

## 📡 Protocole de Communication (Custom Protocol)

Le serveur interprète un protocole textuel strict développé pour l'application :

| Commande | Description | Exemple |
| :--- | :--- | :--- |
| `alias <pseudo>` | Enregistre le client avec un identifiant unique. | `alias Salim` |
| `list` | Affiche la liste des utilisateurs connectés. | `list` |
| `send <user> <msg>` | Envoie un message privé à un utilisateur cible. | `send Bob Salut !` |
| `recv` | Récupère les messages en attente dans la boîte aux lettres. | `recv` |
| `quit` | Déconnecte proprement le client et libère les ressources. | `quit` |

---

## 🏗️ Structure du Projet

Le projet a été construit de manière incrémentale pour valider chaque concept :

* **`serverMess.c`** : Le cœur du projet. Serveur final intégrant threads, mutex et gestionnaire de messages.
* **`clientMess.c`** : Client TCP interactif permettant l'envoi des commandes.
* **`serverMulti.c`** : (Prototype) Test de la montée en charge multi-threads.
* **`serverEcho.c`** : (Prototype) Test de la connectivité TCP basique.

---

## 💻 Installation et Utilisation

Un **Makefile** est fourni pour automatiser la compilation.

### 1. Compilation
```bash
make