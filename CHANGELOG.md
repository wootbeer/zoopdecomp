# Changelog

## 0.1 - first release

### Added
These are new, not in the original game.
- Runs on Windows, Linux, Steam Deck and Android, no DOS or DOSBox needed
- Window or full screen (F11 or Alt+Enter), with the picture scaled to fit; full screen on its own on the Steam Deck
- Game controllers work everywhere with no setup: D-pad or stick moves, A / B / X / Y fire, Start pauses, Back is Esc
- Touch controls on Android: a d-pad or stick and Fire, with Esc, Pause and settings buttons. The layout can be moved and resized, with size, opacity and vibrate settings. The game pauses while the settings are open
- Simple touch controls on PC and Steam Deck touch screens
- Android: pick your game folder once and the app copies the files in
- Android: the on-screen keyboard comes up for your name on the high score table
- Music through an emulated OPL3 (Nuked OPL3) and the game's sampled sound effects, in place of the DOS sound drivers
- Settings and high scores are saved in your user folder, so the game folder can be read only
- The full game decompiled to C, matching the original program (197 of 210 functions byte for byte), with a build of the untouched decompilation (`-DZOOP_ORIGINAL=ON`)

### Fixed
These are fixes to the original game.
- Saving the high scores no longer crashes when the file can't be written
- Reads and writes past the end of the game's tables and screen buffer, which DOS let through, are kept in bounds
