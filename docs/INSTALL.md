# Install / update — 0.1.8

## Source Payload Manager

Dans **Paramètres → Gérer les sources → Ajouter une source**, ajouter le
[catalogue ShadowKraken Switcher](https://raw.githubusercontent.com/Techsan001/ShadowKraken-Switcher/codex/main/payloads.json).
Installer ShadowKraken Switcher depuis cette source une première fois.
Payload Manager utilise ensuite cette source pour vérifier les mises à jour
de cette copie. Une copie importée manuellement reste une entrée locale
distincte. Garder un seul Switcher en mémoire.

## Français

1. Utiliser une console déjà configurée avec un jailbreak compatible, **un seul**
   gestionnaire actif, ShadowMount Plus/Kraken Mount déjà présents et Payload Manager.
   Fermer les jeux et laisser finir les copies/installations pour la mise en place.
2. Télécharger le ZIP **ShadowKraken-Switcher-v0.1.8.zip** depuis la release.
   Vérifier son SHA-256 avec le fichier `SHA256SUMS.txt` publié.
3. Extraire le ZIP sur le PC. Le fichier utile est **shadowkraken.elf**.
   Ce n'est pas un PKG : ne pas passer par Package Installer.
4. Avec le FTP déjà utilisé pour les homebrews, créer `/data/shadowkraken/`
   si nécessaire et y copier `shadowkraken.elf`. Pour une mise à jour, conserver
   une copie de l'ancien ELF et arrêter seulement l'ancienne instance du
   contrôleur avec votre procédure habituelle avant de charger la nouvelle.
   Si Payload Manager utilise sa propre copie, mettre aussi cette copie à jour.
   Garder un seul contrôleur en mémoire pendant la mise à jour.
5. Charger ce ELF avec le chargeur ELF ou Payload Manager habituel. Le premier
   chargement enregistre sa tuile et ne déclenche aucun changement de gestionnaire.
6. Sur la PS5, ouvrir **Contenu multimédia → ShadowKraken**. Le sélecteur montre
   le gestionnaire actif ; son bouton propose l'autre. Le délai réglable reste
   à trois secondes par défaut. Le réglage du délai seul ne bascule pas.
   Si les deux gestionnaires sont détectés et au repos, choisir celui à garder
   puis confirmer l'arrêt indiqué à l'écran.
7. Si un jeu est ouvert, vérifier son nom et confirmer uniquement si sa fermeture
   est souhaitée. La progression non sauvegardée peut être perdue. Annuler laisse
   le jeu et le gestionnaire en place. Après acceptation, la page revient à l'accueil
   et les notifications indiquent fermeture, arrêt, délai et lancement.

L'interface PS5 utilise **8099**. Depuis le PC, `http://<IP-PS5>:8099/` montre
l'état ; les commandes restent réservées au navigateur de la console ouvert par
la tuile. **18099 est seulement le simulateur PC**, et 8099 n'est pas un port
d'envoi de ELF. L'autoload existant n'est pas modifié par ShadowKraken.

Si le ELF seul a été téléchargé sous son nom versionné, le renommer en
`shadowkraken.elf` pour le chemin de copie ci-dessus.

En cas d'état inconnu, d'arrêt incomplet ou de fermeture refusée, le basculement
doit rester bloqué. Ne pas forcer de démontage. Fermer le jeu manuellement si
nécessaire et utiliser la procédure de récupération habituelle de la console.
Pour revenir en arrière, remettre l'ancien ELF sauvegardé après l'arrêt de
l'instance du contrôleur ; les jeux, sauvegardes et réglages des gestionnaires
ne sont pas à remplacer. Un redémarrage/jailbreak propre peut être nécessaire
si l'état d'un gestionnaire est incertain.

## English

Use the ZIP's `shadowkraken.elf`, not a source archive or a PKG installer.
With games/file operations closed, keep a backup of any old controller ELF,
place the new one at `/data/shadowkraken/shadowkraken.elf`, and load it using
your existing compatible ELF loader or Payload Manager. Keep only one controller
instance. First load registers the **ShadowKraken** media tile without switching.
Open the tile, check the active manager/game name, and choose the other manager.
Closing a running game requires confirmation and can lose unsaved progress.

The console UI is port **8099**, the optional PC simulator **18099**. Network
state reads are available from the PC; switching commands are console-local.
Existing manager installation and autoload remain your own configuration.
If cleanup fails, do not force an unmount or run both managers. Keep your backups
and use your console's normal recovery procedure for an uncertain manager state.
