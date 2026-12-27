# Dub Echo

A stereo LV2 delay for live dub sessions. Use it on a send/return or as an insert, then map its controls to your MIDI controller.

[Français](README.fr.md)

## Install

### From a release

Download `dub-echo-lv2-linux-x86_64.tar.gz` from the project's GitHub Releases page and extract it into your LV2 plugin directory:

```sh
mkdir -p ~/.lv2
tar -xzf dub-echo-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

### Build from source

On Debian or Ubuntu:

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Rescan plugins in your DAW and load **Dub Echo** on an audio track or effect return.

## Controls

- **Delay Time / Tempo Sync / Note Division** — free delay time or host-tempo sync
- **Feedback** — repeat level; **Echo Throw** temporarily raises it while held
- **Feedback High-Pass / Low-Pass** — shape the repeats
- **Drive** — saturation in the feedback loop
- **Ping-Pong** — alternate repeats between left and right
- **Dry / Wet** — defaults to 100% wet for send/return use

Tempo sync follows the host transport when available; otherwise it uses 120 BPM. Map **Echo Throw** to a momentary MIDI button.

Licensed under GPL-3.0-only. See [LICENSE](LICENSE).
