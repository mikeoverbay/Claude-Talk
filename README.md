# Claude Talk

**Idea and design: mikeoverbay.** Copyright (c) 2026 mikeoverbay. If you use it or build on it, keep this name and the [LICENSE](LICENSE) with it.

A green head with blue eyes for Windows. Its mouth moves with Claude's voice while you talk with the Claude desktop app, and it can show both sides of the talk as subtitles.

![The green face with subtitles beside it](face.png)

## What is new in 1.1

- The face is now a **3D head** that turns, with real depth in lips, lids, nose and ears.
- It wears a **skin**: dark green glass with glowing lines, or brushed metal, or the lines alone. Press **K** to change it.
- The eyes are **blue**.
- The flat face of version 1.0 is still there: press **D**.

![Green glass, metal, lines only, and the flat face](looks.png)

**This is a private hobby project. It is not made, checked or supported by Anthropic.** Claude is a trademark of Anthropic.

## Start in three steps

1. Download `release/Claude Talk Setup.exe` and double-click it. Windows may warn you, because it is not signed. If you would rather not trust a finished program, build it yourself (see below).
2. Press **Install**, then **Start Claude Talk**.
3. Start a voice talk in the Claude desktop app. When Claude speaks, the mouth moves.

The installer needs no administrator and downloads nothing. It installs only for you, into `%LOCALAPPDATA%\Programs\Claude Talk`: the program, the help, the license, the film script with an example, and the subtitle helper. It makes two entries in the Start menu, **Claude Talk** and **Claude Talk Help**. Starting together with Windows is a choice that is off. To remove it: Windows Settings, Apps. That takes away what was installed and the settings; files of your own stay.

If you have a second, really small screen (up to about 1024 x 800), the face fills it. Otherwise it opens as a small window at the top right of your main screen. Press **M** to move it.

Without installing: `release/Claude Talk.exe` runs from any folder. Put `help.html` and `face.png` beside it, and the help works too.

## Where the instructions are

- After installing: **Claude Talk Help** in the Start menu.
- In the face: right-click it and choose **Help**, or press **F1**. **About** in the same menu shows whose idea it is and the license.
- Here: [help.html](help.html). GitHub shows only its source text, so download it together with `face.png` and open it in a browser. The most important things are also on this page.

## What you need

| | |
|---|---|
| Windows | 11, or a recent 10. Microsoft names Windows 10 build 20348 for hearing one program only. Where Windows cannot do that, the face hears everything the PC plays. |
| Graphics | Anything with OpenGL 3.3, so nearly every PC of the last ten years. It needs little: about 10 % of one processor core and 31 MB of graphics memory (the flat face: 4 % and 12 MB) on the PC it was made on. |
| Claude desktop app with voice | For the live mouth. In a web browser it works too: press **L**, then the face hears everything. |
| Python 3 | Only for the subtitles of a call. |
| [ffmpeg](https://ffmpeg.org) | Only for making films. |
| Visual Studio with C++ | Only for building. |

No special screen, camera or microphone is needed.

## Keys

Click on the face first, or right-click it or the green icon next to the clock for a menu.

| Key | |
|---|---|
| M | next screen, and after the last one the small window |
| L | hear only the Claude app / hear everything the PC plays |
| Right / Left arrow | mouth later / earlier, for speakers or headphones that lag |
| K | next skin of the 3D head: green glass, lines only, metal |
| D | 3D head / flat face |
| E | next expression: calm, happy, wondering, thinking |
| W | subtitles on / off |
| F1 | help |
| Space | be quiet now |
| S | other programs may speak through the face: on / off |
| Esc | close |

Drag the small window with the mouse; the wheel makes it bigger or smaller. Your choices are kept in `Claude Talk.ini` next to the program.

## Subtitles

Your words stand at the top right in amber, Claude's at the bottom right in green. Newer lines push the older ones up. When you speak again after a pause of 4 seconds, a clean page begins (`pause=4` in `Claude Talk.ini`, 0 is never).

Any program can send lines:

```
"Claude Talk.exe" --show "What did you say?" --who me
"Claude Talk.exe" --show "I said hello." --who claude
"Claude Talk.exe" --subtitles off
```

**For a voice talk in Claude Code** there is a small helper:

```
python call_words.py "C:\path\to\the\session.jsonl"
```

Honestly said: this helper reads the log file that Claude Code writes on your own PC, and picks out the lines of the voice talk. That log is not an official interface. Its format can change with any update, and then the subtitles stop until somebody adapts the helper. It reads only the one file you name, writes nothing and sends nothing to the internet. The logs are in `.claude\projects` in your user folder, one folder per project and one file per session; the newest file is usually the talk that is going on.

## Let it speak

A Windows voice on your PC speaks the text **aloud**, one sentence after the other, and waits while Claude is speaking:

```
"Claude Talk.exe" --say "The work is done." --from "My script" --mood happy
```

`--voice mark`, `zira` or `david` (US English Windows voices; if one is missing, your normal Windows voice speaks). `--mood` is `happy`, `wondering`, `thinking` or `calm`. `{Una=Oona}` shows *Una* and says *Oona*.

## Make a film

Write a text file, one sentence per line, with an expression in front if you like (see `film_example.txt`):

```
happy|Hello! This is my face.
```

Drag it onto `make_video.bat`, or for more choices:

```
make_video.bat script.txt film.mp4 1280x720 mark subtitles
```

Nothing is heard in the room. For another look, start the program itself: `"Claude Talk.exe" --film script.txt film.mp4 1280x720 mark subtitles --metal` (or `--glass`, `--lines`, `--flat`).

With `subtitles` the picture must be at least one and a half times as wide as high.

## Privacy

- It listens to what the PC plays, never to the microphone.
- No sound and no words are saved or sent anywhere. It has no network code.
- Any program running on your PC can send it words. Programs on other PCs cannot.

## Known limits

- During a call the face hears only sound and guesses the mouth from it. That fits well, but not every single letter. It is about a tenth of a second behind the voice.
- It was made for English. Other languages move the mouth too, but nobody has tested how well.
- Short chimes do not move the mouth. A low, warm hum can still do it.
- The Claude app is found by its program name and folder. If a new version changes them, press **L**.
- So far it has been used on one PC with Windows 11.

## Build it yourself

Install Visual Studio with "Desktop development with C++", then double-click `build.bat`. There are no other libraries to fetch.

- `build_setup.bat`: builds the program and the installer, and puts both into `release\`. The source of the installer is in `setup\`, the version number in `version.h`.
- `"Claude Talk Setup.exe" --quiet --test "C:\some\empty folder"`: installs into that folder only, without touching Windows. `--uninstall` with the same words removes it again.
- `build_new.bat`, then `swap.bat`: replaces a face that is open. The words on it stay.
- `build.bat test`: makes `build\talk_test.exe` for the checks. Silent ones are `--flow`, `--timing` and `--melody`. `--check` tries whether the graphics card can draw every look; what it cannot draw is left out by itself, down to the flat face. `--play` and `--selftest ... aloud` are heard in the room.
- `tools\head_shape.py`, `make_head.py`, `paint_skins.py`: how the head and its skins are made, from formulas alone. They need numpy, scipy and Pillow. `python tools\make_head.py`, then `python tools\paint_skins.py 1024`, then build.
- `tools\`: how the mouth was taught. Needs Python with numpy and scipy.

## What is not our own

- **Microsoft Windows**: the program uses parts that every Windows has, such as OpenGL, GDI+, the sound system, the speech voices and the fonts Bahnschrift or Segoe UI. None of them is included here.
- **Microsoft C++ runtime**: built into the finished `Claude Talk.exe` under the terms of Visual Studio.
- **How the mouth was taught**: `lips_net.h` holds the numbers of a very small network. It learned them on one PC from sentences spoken by the Windows voices David, Zira and Mark, and from the mouth positions that Windows reports for them. Only these computer voices were used, never Claude's voice, and no sound is included.
- **ffmpeg, Python, numpy, scipy, Pillow**: separate programs with licenses of their own, not included.

The code was written with Claude Code.

## License

MIT, see [LICENSE](LICENSE).
