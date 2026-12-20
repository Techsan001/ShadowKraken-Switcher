# ShadowKraken Switcher — 0.1.8

**Version expérimentale**, développée avec l'aide
d'**OpenAI Codex**. Le mainteneur a réalisé les essais sur sa PS5.

La version **0.1.6** ajoute 24 langues choisies selon la langue de la console,
ainsi que la version affichée dans le sélecteur. [Détails et portée des essais](LOCALIZATION.md).

Avec la **0.1.8**, si les deux gestionnaires tournent au repos et que leur état
est vérifié, **Garder Kraken Mount** et **Garder ShadowMount Plus** permettent
d'arrêter uniquement l'autre processus, après confirmation. Le sélecteur
vérifie que le gestionnaire choisi est prêt. En cas d'échec, il affiche
l'erreur et l'état observé des deux processus.

Une seule tuile **ShadowKraken**, dans Contenu multimédia, permet de passer
entre ShadowMount Plus et Kraken Mount. Le sélecteur indique le gestionnaire
actif et propose l'autre. Le nom du jeu ouvert apparaît au-dessus du bouton
et dans la confirmation, y compris pour les jeux installés identifiés par PPSA.

Si un jeu tourne, le bouton propose de le fermer puis de basculer. La confirmation
nomme le jeu : Annuler ne ferme rien. Après confirmation, sa fermeture est vérifiée,
puis le gestionnaire est arrêté proprement. Le sélecteur attend la disparition
observée du processus et des montages, laisse le délai choisi (3 secondes par
défaut), puis lance l'autre gestionnaire. Les étapes apparaissent en notifications.
La progression non sauvegardée peut être perdue en fermant le jeu.

## Télécharger et installer

[Version 0.1.8](https://github.com/Techsan001/ShadowKraken-Switcher/releases/tag/v0.1.8)

Prenez le ZIP d'installation : il contient `shadowkraken.elf`, le guide et les
licences. Le ELF seul est aussi disponible, avec les mêmes octets. Vérifiez le
SHA-256 avec `SHA256SUMS.txt`. Les archives « Source code » ne sont pas des PKG.

**C'est un payload ELF, pas un PKG.** Le guide [INSTALL.md](INSTALL.md) détaille
la copie initiale, le chargement, l'ouverture de la tuile et le retour à l'ancien
ELF. Le jailbreak, les gestionnaires et Payload Manager doivent être déjà présents.

## Essais réalisés

La 0.1.8 a passé 53 tests locaux. Le mainteneur a confirmé les deux choix
**Garder** sur sa PS5, avec ShadowMount Plus 1.7beta12 et Kraken Mount 0.6.0.
[Détail des contrôles](VALIDATION.md#current-018--20-december-2026).

La 0.1.6 a passé 45 tests du moteur/résolveur/localisation, les 24 langues dans
un navigateur isolé, les confirmations et le simulateur au repos. Sur la PS5,
la détection du français, les ressources servies, le gestionnaire actif et le
lancement automatique inchangés ont été vérifiés au repos. Les essais avec jeux
ci-dessous concernent les versions antérieures ; ils n'ont pas été rejoués pour
la localisation. Aucune langue de la console n'a été modifiée.

Le 6 décembre 2026 sur PS5 **13.20**, ShadowMount Plus **1.7beta12**, Kraken
Mount **0.4.4** et Payload Manager **0.6.6** :

- Crisis Core fermé automatiquement après confirmation, puis passage de Kraken à ShadowMount.
- Little Nightmares III fermé après confirmation, puis retour à Kraken.
- Lancement de Little Nightmares III et de Crash Bandicoot 4 après basculement.
- En 0.1.5 : nom de Crash puis d'ASTRO BOT affiché, confirmation correcte,
  fermeture des jeux et passage dans les deux sens confirmés par l'utilisateur.

Les journaux et processus ont confirmé les transitions 0.1.4, avec environ
3,2 secondes d'attente avant le nouveau lancement. La 0.1.5 ajoute les noms et
a été essayée en usage réel. [Détail et limites des essais](VALIDATION.md).
Cela ne valide pas toutes les consoles, toutes les images USB, de longues
sessions de jeu, les sauvegardes ni les cycles veille/réveil.

## Ports et comportement

Sur ordinateur : `http://<IP-PS5>:8099/` permet de consulter le sélecteur.
Sur la PS5 : la tuile ouvre `http://127.0.0.1:8099/` et autorise les commandes.
**18099 sert seulement à la simulation PC.** 8099 ne sert pas à envoyer le ELF.

La séquence automatique de Payload Manager n'est pas modifiée. Les deux moteurs
restent distincts et ne sont pas lancés ensemble. Une opération en cours,
un état inconnu ou un arrêt incomplet bloque le basculement. Le nom de tuile
ShadowKraken et les identifiants historiques sont conservés.

## Versions précédentes

Les prototypes sont expliqués dans [HISTORY.md](HISTORY.md), y compris les causes
des échecs et leurs corrections. Leurs exécutables ne sont pas proposés.
**0.1.5 est le point de départ des releases publiques.**

Crédits et licences : [CREDITS.md](../CREDITS.md). Projet indépendant des auteurs
des gestionnaires ; ni Sony ni OpenAI ne le publient officiellement.
