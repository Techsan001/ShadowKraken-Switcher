# Internal prototypes and first public release

**0.1.5 is the first basic public release.** Earlier builds were local prototypes.
They are documented for transparency; their executables are not distributed here.

| Version | What happened | Correction / disposition |
|---|---|---|
| 0.1.0 | Initial small selector and idle handovers tested | Internal prototype; no download |
| 0.1.1 | Combined icon and tile presentation | Internal visual iteration; no download |
| 0.1.2 | An open game under Kraken blocked the close offer | Kraken's `running` array and `paused` flag were incorrectly treated as a file/install operation. Failed prototype; no download |
| 0.1.3 | The confirmation appeared, but accepting it crashed the controller; game and manager stayed running | Metadata lookup used roughly 80 KiB of local stack on the worker thread. The console fault was located before the close API call. Failed prototype; no download |
| 0.1.4 | Metadata/preparation buffers moved off the small worker stack; LncUtil initialized once; game pause separated from actual work | Real confirmed-close handovers succeeded both ways. Internal validated baseline; no download |
| **0.1.5** | Open-game name above the button and in confirmation, installed-title metadata lookup, language/Unicode handling | **First basic public release**; real Crash / ASTRO BOT trials reported successful |

0.1.4 adds compiler stack-usage reports and rejects local frames above 32 KiB.
The close flow keeps the manager until the same identified game has closed;
it does not force-unmount or kill a manager to hide an error.

## Historique en français

La 0.1.2 confondait la pause d'analyse provoquée par un jeu ouvert avec une
opération de fichiers : le bouton de fermeture restait bloqué. La 0.1.3
affichait la confirmation, mais une allocation trop grande sur la pile du
thread faisait planter le contrôleur. La 0.1.4 a corrigé ces points et passé
les essais réels de fermeture/basculement dans les deux sens. La 0.1.5 ajoute
les noms des jeux, y compris installés, et constitue la première base publique.
Les versions défaillantes sont expliquées ici, sans fichiers à télécharger.
