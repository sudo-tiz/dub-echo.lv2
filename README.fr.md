[English](README.md)

# Dub Echo

Délai stéréo LV2 pour le dub, en insertion ou en envoi/retour.

![Dub Echo dans Carla](dub-echo_in_carla.png)

## Installation

Télécharger `dub-echo-lv2-linux-x86_64.tar.gz` depuis GitHub Releases, puis l’extraire :

```sh
mkdir -p ~/.lv2
tar -xzf dub-echo-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

Ou compiler depuis les sources sous Debian/Ubuntu :

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Actualiser les plugins et charger Dub Echo sur une piste audio ou un retour d’effet.

## Commandes

- **Delay Time / Tempo Sync / Note Division** : délai libre ou synchronisé.
- **Tempo Source / Tap Tempo** : sélection du tempo de l’hôte ou du tempo tapé ; **Detected BPM** affiche le tempo sélectionné. Activer **Tempo Sync** pour l’utiliser. Le tempo par défaut est de 120 BPM.
- **Feedback / Echo Throw** : niveau des répétitions et augmentation temporaire tant que la commande est maintenue.
- **Feedback High-Pass / Low-Pass / Drive** : filtrage et saturation de la boucle de feedback.
- **Ping-Pong** : alternance des répétitions entre les canaux.
- **Dry / Wet** : réglé à 100 % d’effet par défaut pour un usage en envoi/retour.

Associer **Echo Throw** et **Tap Tempo** à des boutons MIDI momentanés.

### Presets

Sélectionner **Classic Tape**, **Synced Dub**, **Ping Pong** ou **Short Slap** dans l’hôte (par exemple Carla ou Ardour). Les presets sont réglés à 100 % d’effet pour un envoi/retour ; diminuer **Dry / Wet** en insertion. Les presets synchronisés utilisent le tempo de l’hôte.

Licence : GPL-3.0-only. Voir [LICENSE](LICENSE).
