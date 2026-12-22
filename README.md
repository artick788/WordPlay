# WordPlay
![Ubuntu Build](https://github.com/artick788/WordPlay/actions/workflows/ubuntu.yml/badge.svg?branch=main)

Practice your Spanish vocabulary with cards.

## Features
- **Chapters**: group your words per lesson. Import a word file as a chapter, or create a chapter and type the words
  yourself. Words are saved by WordPlay, so the files are only needed once.
- **Word editor**: add, edit (double-click) and remove words, add more words from a file, or export a chapter to a file
- **Practice**: Spanish to English, English to Spanish or both, shuffled, only your hard words, and as many cards as you
  like. Missed cards come back at the end of the session and can be practiced again afterwards.
- **Statistics**: how well you know every word, hardest first

## Word files
One word per line, the Spanish word and its translation separated by `=`. Blank lines and lines starting with `#` are
ignored. A file is imported as a chapter named after the file; importing a file again only adds the words that are new.
```
# Unidad 1
hola = hello
la manzana = the apple
```
Files or folders given on the command line (`WordPlay unidad1.txt unidad2.txt`) are imported and only they are
practiced.

## Shortcuts
| Shortcut               | Action                          |
|------------------------|---------------------------------|
| Space                  | Reveal the card                 |
| Right / Left           | Got it / Missed it              |
| Ctrl+Enter             | Start a session                 |
| Ctrl+N                 | New chapter                     |
| Ctrl+O                 | Import word files               |
| Ctrl+T                 | Statistics                      |
| Ctrl+S                 | Save (saved automatically too)  |

## Data
Everything is stored in `~/.config/WordPlay/settings_WordPlay.json` under the `Library` key. On the first start after
the update to chapters, the word files the old version remembered are imported as chapters, with your statistics and
game options. The original settings file is kept as `settings_WordPlay.pre-chapters-backup.json`.

## Installing
WordPlay is installed as a Debian package, so apt can upgrade and remove it. It shows up in your app launcher as
"WordPlay", or start it from a terminal with `WordPlay`. Your data in `~/.config/WordPlay` is never touched by
installing, upgrading or removing.

**From a build**: download `wordplay_<version>_amd64.deb` from the artifacts of a workflow run or from the
[releases](https://github.com/artick788/WordPlay/releases) and install it:
```bash
sudo apt install ./wordplay_*.deb
```

**From source**: clone the repository and run the install script. It builds the app, makes the `.deb` and installs it
with apt. Run it again to upgrade.
```bash
git clone git@github.com:artick788/WordPlay.git
cd WordPlay
./install.sh
```
Use `./install.sh --user` to install in `~/.local` instead, without root (make sure `~/.local/bin` is on your PATH).

**Uninstall**: `sudo apt remove wordplay`

## Releasing
Every push is built, tested and packaged by the Ubuntu workflow, the `.deb` is an artifact of the run. Pushing a tag
`v*` also publishes it as a GitHub release:
```bash
git tag v1.0.0
git push origin v1.0.0
```
Bump `VERSION` in `project()` in `CMakeLists.txt` for a new release. The workflow comes from VelyraBuildUtils and is
pinned to the same commit as the `VelyraBuildUtils` submodule: update both together.
