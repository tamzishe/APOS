# APOS Music Player

An iPod Nano-inspired music player, built with Qt Widgets and run on a Raspberry Pi Zero using a PCM5012A DAC module and LCD HAT.

## About APOS

APOS is a from-scratch embedded music player project, developed in three stages:

- **Stage 1 ** — Windows desktop application, built with Qt Widgets and Qt Multimedia. This stage designs and refines the UI, playback logic, and iPod-style interaction model before touching hardware.
- **Stage 2 (current)** — Port for a Raspberry Pi Zero with a working display, powered by a laptop or wall adapter.
- **Stage 3** — Fully portable, battery-powered device with charging built in!

## Features

- Recursively scans a music folder for audio files (`.mp3`, `.flac`, `.wav`, `.m4a`, `.ogg`)
- Reads title, artist, album, and embedded cover art from each file's tags (via Qt Multimedia — no external tag-reading library required)
- Custom list view showing title, artist, and album art per song
- Click a song to play it; click the currently playing song again to open a fullscreen Now Playing view
- Fullscreen Now Playing view with enlarged cover art, title, and artist
- Full keyboard control, modelled to mimic the iPod Nano's click wheel (see below)

## Keyboard Controls

| Key | Action |
|---|---|
| ← | Restart the current song, or skip to the previous song if pressed within the first few seconds |
| → | Skip to the next song |
| ↑ | Move selection up (list view) / Toggle play-pause (Now Playing view) |
| ↓ | Move selection down (list view) / Return to the list (Now Playing view) |
| Enter | Play the selected song |
| + | Increase volume |
| − | Decrease volume |

## Steps for building

coming soon!!
