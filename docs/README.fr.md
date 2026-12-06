# ShadowKraken Switcher — expérimental

Petit sélecteur PS5 entre ShadowMount Plus et Kraken Mount, développé avec l'aide
d'**OpenAI Codex** à partir d'un besoin concret de l'utilisateur.

Il montre quel gestionnaire est détecté. Un bouton propose de lancer l'autre :
arrêt propre demandé, attente de disparition du processus et des montages observés,
délai réglable (3 secondes par défaut), puis lancement via Payload Manager.
Le choix revient à l'accueil et les étapes apparaissent dans les notifications.

Ce programme conserve les deux payloads existants. Il ne fusionne pas leurs
moteurs et ne les fait pas tourner simultanément. Il ne change ni les jeux,
ni leurs sauvegardes, ni la séquence automatique de Payload Manager.

## État actuel

Le moteur C a des tests sur PC. Des basculements sans jeu ont été observés sur
une PS5 en 13.20, avec ShadowMount Plus 1.7beta12 et Kraken 0.4.4.
Cela ne valide pas encore les jeux après basculement, tous les montages USB,
la restauration complète des hooks ou le retour de veille.

Le dépôt reste **privé jusqu'aux derniers essais et à une décision explicite de
publication**. Il n'y a pas de release binaire à ce stade. Le renommage de cette
copie préparée n'a pas été déployé sur la console.

## Compilation et essais

**Sur le réseau :** ouvrez `http://<IP-PS5>:8099/` pour consulter le sélecteur
et son état. Sur la console, la tuile ouvre `http://127.0.0.1:8099/` et permet
les commandes de basculement. Le port **18099** sert uniquement à la simulation
sur PC : ce n'est pas le port de la PS5. Le port 8099 sert l'interface après le
chargement du ELF ; il ne sert pas à envoyer le ELF à la console.

Les commandes sont dans le [README principal](../README.md). La simulation locale
ne commande pas la console. Les essais PS5 restent manuels et doivent suivre
[TESTING.md](TESTING.md), avec un jeu fermé avant chaque basculement.

Le nom de la tuile devient ShadowKraken Switcher ; les identifiants techniques
historiques `/data/shadowkraken/`, `SKRK00001` et le port 8099 sont conservés.
Il s'agit d'un projet distinct de l'ancien ShadowKraken de MNeroba/Ribelio.

Les crédits, les licences et les limites sont fournis avec les sources.
