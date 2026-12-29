[Français](README.fr.md)

# Dub Echo

Stereo LV2 dub delay for a send/return or insert.

![Dub Echo in Carla](dub-echo_in_carla.png)

## Install

Extract `dub-echo-lv2-linux-x86_64.tar.gz` from the project's GitHub Releases page:

```sh
mkdir -p ~/.lv2
tar -xzf dub-echo-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

Or build from source on Debian/Ubuntu:

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Rescan plugins and load Dub Echo on an audio track or effect return.

## Controls

- **Delay Time / Tempo Sync / Note Division**: free or synchronized delay.
- **Tempo Source / Tap Tempo**: select host or tapped tempo; **Detected BPM** displays the selected tempo. Enable **Tempo Sync** to use it. The fallback is 120 BPM.
- **Feedback / Echo Throw**: repeat level and temporary boost while held.
- **Feedback High-Pass / Low-Pass / Drive**: filter and saturate the feedback loop.
- **Ping-Pong**: alternate repeats between channels.
- **Dry / Wet**: defaults to 100% wet for send/return use.

Map **Echo Throw** and **Tap Tempo** to momentary MIDI buttons.

### Presets

Select **Classic Tape**, **Synced Dub**, **Ping Pong**, or **Short Slap** in the host (such as Carla or Ardour). Presets are 100% wet for send/return use; lower **Dry / Wet** for an insert. Synchronized presets use the host tempo.

License: GPL-3.0-only. See [LICENSE](LICENSE).
