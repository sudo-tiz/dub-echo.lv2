# Dub Echo

Délai stéréo LV2 pour les sessions dub live. Utilise-le en send/return ou en insert, et mappe ses commandes sur ton contrôleur MIDI.

[English](README.md)

## Installation

### Depuis une release

Télécharge `dub-echo-lv2-linux-x86_64.tar.gz` depuis la page GitHub Releases du projet, puis extrais l’archive dans ton dossier de plugins LV2 :

```sh
mkdir -p ~/.lv2
tar -xzf dub-echo-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

### Depuis les sources

Sous Debian ou Ubuntu :

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Rescanne les plugins dans ton DAW et charge **Dub Echo** sur une piste audio ou un retour d’effet.

## Commandes

- **Delay Time / Tempo Sync / Note Division** — temps libre ou synchronisé au tempo de l’hôte
- **Feedback** — niveau des répétitions ; **Echo Throw** l’augmente temporairement tant que le bouton est maintenu
- **Feedback High-Pass / Low-Pass** — façonnent les répétitions
- **Drive** — ajoute de la saturation dans la boucle ; un plafond doux limite les échos
- **Ping-Pong** — alterne les répétitions entre gauche et droite
- **Dry / Wet** — réglé à 100 % wet par défaut pour un usage send/return
- **Tempo Source / Tap Tempo** — choisit le tempo de l’hôte ou le tempo tapé avec un bouton momentané ; **Detected BPM** affiche le tempo mesuré

La synchro suit la source choisie ; le tempo de l’hôte vaut 120 BPM s’il est indisponible. Mappe **Echo Throw** et **Tap Tempo** sur des boutons MIDI momentanés.

Sous licence GPL-3.0-only. Voir [LICENSE](LICENSE).
