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
- **Drive** — saturation dans la boucle de feedback
- **Ping-Pong** — alterne les répétitions entre gauche et droite
- **Dry / Wet** — réglé à 100 % wet par défaut pour un usage send/return

La synchro suit le transport de l’hôte s’il fournit le tempo ; sinon, le délai utilise 120 BPM. Mappe **Echo Throw** sur un bouton MIDI momentané.

Sous licence GPL-3.0-only. Voir [LICENSE](LICENSE).
