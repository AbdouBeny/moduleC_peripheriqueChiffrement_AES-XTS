# blkdev_enc : Périphérique de Bloc Chiffré (Kernel Module)

Un module noyau Linux qui crée un périphérique de bloc virtuel chiffré de manière transparente. Les données écrites sur ce périphérique sont chiffrées à la volée à l'aide de l'algorithme AES en mode XTS et sauvegardées dans un fichier image classique.

## Fonctionnalités Principales

* **Chiffrement Transparent :** Utilisation de l'API cryptographique du noyau Linux (AES-XTS par défaut).
* **Sécurité par Keyring :** La clé de chiffrement n'est pas passée en clair dans les paramètres du module. Elle est récupérée de manière sécurisée depuis le *kernel keyring* de Linux.
* **Architecture Moderne :** Utilisation de l'API `blk-mq` (Block Multi-Queue) pour la gestion des requêtes d'entrée/sortie.
* **Fichier de Sauvegarde :** Le stockage réel se fait dans un fichier régulier (par défaut `/tmp/blkdev_enc.img`), sans verrouillage global (`file_lock`), ce qui permet des I/O concurrentes performantes.

---

## Prérequis

Pour compiler et utiliser ce module, vous aurez besoin des éléments suivants sur votre système Linux :

* Les en-têtes de votre noyau (ex: `linux-headers-$(uname -r)` sous Debian/Ubuntu).
* Les outils de compilation (`gcc`, `make`).
* L'outil `keyctl` (paquet `keyutils`) pour injecter la clé dans le noyau.

---

## Compilation

Clonez le dépôt et lancez la commande `make` dans le répertoire du projet :

```bash
git clone <votre-lien-github>
cd blkdev_enc
./test.sh
```

---

## Avertissement
Ce projet est un projet académique/expérimental impliquant le développement au niveau du noyau (Kernel Space). Une erreur dans le code peut entraîner un Kernel Panic et le plantage du système. Il est fortement recommandé de tester ce module dans une machine virtuelle (VM). Ne l'utilisez pas pour stocker des données critiques en production.