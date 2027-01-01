# Balloon Shooter

My first-year (1-1) term project, and the new version I made of it four years later. Both are made with **iGraphics**.

[![The 2023 and 2027 versions playing side by side](docs/old-vs-new.gif)](docs/old-vs-new.mp4)

**[Download the game for Windows](https://github.com/Anika-34/1-1-project/releases/latest)** · **[Watch the old vs new video](docs/old-vs-new.mp4)** (31 seconds, no sound)

| | 2023 | 2027 |
|---|---|---|
| **Folder** | [`sample`](sample) | [`balloon-shooter-2027`](balloon-shooter-2027) |
| **Start screen** | ![2023 start screen](docs/2023-start.png) | ![2027 start screen](docs/2027-start.png) |

The `sample` folder is the original project, kept exactly as I left it.

## Why I made a new version

I opened my first-year project again and wanted to give it the polish it never had, without losing what it was. So I set a few rules:

- **Keep the original.** It shows where I started, so it stays in this repo untouched.
- **Stay in iGraphics.** The new version uses the same `iGraphics.h`, with no changes to it.
- **Fix what was broken.** The score list could crash the game, and every picture was read from disk again on every frame.
- **Make it more fun.** Rounds were long, and every shot was worth the same.

## What changed

| | 2023 | 2027 |
|---|---|---|
| **Bullets per round** | 30 and 50 | 15 and 25, for quicker rounds |
| **Scoring** | 10 points per balloon | Combos up to x4 |
| **Balloons** | One kind in four colours | Six kinds, each with its own effect |
| **Pictures** | Small BMP files, read from disk on every frame | Redrawn art, loaded once and kept on the graphics card |
| **Movement** | A fixed step per timer tick | Based on real time, so the speed is the same on every computer |
| **High scores** | Room for 20, with no limit check | Top 10, and a damaged file can't crash it |
| **Names** | A space broke the score file | Spaces work |
| **Window** | Made for 1200 × 600 | Any size, with full screen |

## How to play

| Key | Action |
|---|---|
| Up / Down | Move |
| Enter or Space | Shoot |
| P or Esc | Pause |
| F11 | Full screen |
| Mouse, or Tab and Enter | Menus |

Hits in a row are worth x2, x3, then x4. A miss or a bomb takes you back to x1.

| | Balloon | What it does |
|---|---|---|
| <img src="balloon-shooter-2027/art-source/b.svg" width="36" alt="Blue balloon"> | Normal | 10 points |
| <img src="balloon-shooter-2027/art-source/gold.svg" width="36" alt="Gold balloon with a star"> | Gold | Small and fast, 50 points |
| <img src="balloon-shooter-2027/art-source/armour.svg" width="36" alt="Grey balloon with metal bands"> | Armoured | Takes two hits, 30 points |
| <img src="balloon-shooter-2027/art-source/slow.svg" width="36" alt="Purple balloon with a clock"> | Clock | 10 points, and slows the balloons for 4 seconds |
| <img src="balloon-shooter-2027/art-source/ammo.svg" width="36" alt="Teal balloon with bullets"> | Ammo | 10 points and 3 extra bullets |
| <img src="balloon-shooter-2027/art-source/bomb.svg" width="36" alt="Angry black bomb"> | Bomb | Don't shoot it! Costs 20 points and your combo |

<details>
<summary>More screenshots</summary>

![Choosing a level](docs/2027-levels.png)
![Instructions screen](docs/2027-instructions.png)

</details>

## Run it

### Download (Windows)

1. Get `BalloonShooter.zip` from the [latest release](https://github.com/Anika-34/1-1-project/releases/latest).
2. Right-click it and choose **Extract All**.
3. Open the folder and double-click `BalloonShooter.exe`.

Windows may show a "Windows protected your PC" message, because the game isn't signed. Choose **More info**, then **Run anyway**.

### Build the 2027 version

You need MinGW in `C:\MinGW`, with the GLUT and GLAUX headers and the GLUT library that iGraphics uses. Then run:

```bat
cd balloon-shooter-2027
build.bat
```

I build it with MinGW GCC 6.3.

### Build the 2023 version

Open `sample/sample.cbp` in Code::Blocks, or run this in PowerShell:

```powershell
$env:PATH = "C:\MinGW\bin;$env:PATH"
cd sample
g++ -g iMain.cpp -o bin\Debug\sample.exe -lopengl32 -lglu32 -lglut32 -lglaux -lwinmm -lgdi32
.\bin\Debug\sample.exe
```

Run it from inside `sample`, because it looks for its pictures there.

## How the new version is organised

```
balloon-shooter-2027/
├── iMain.cpp      drawing, mouse and keyboard: iDraw(), iMouse(), iKeyboard()
├── game.cpp       the rules: movement, hits, combos, scores
├── game.h         points, combo limit and slow-motion time, easy to change
├── iSmooth.h      extra iGraphics-style functions
├── iGraphics.h    the same file as in 2023
├── assets/        pictures, fonts and sound
└── art-source/    the drawings as SVG files
```

- **`iSmooth.h`** adds what iGraphics doesn't have: pictures that load once and resize smoothly, round boxes and real fonts. It calls OpenGL, which iGraphics itself is built on.
- **Buttons are listed once.** The same list draws them and checks the clicks, so the two can't disagree.
- **Hits check the whole path of a bullet** between two frames, so a fast bullet can't jump over a balloon.

**Known limits:** it runs on Windows only, and player names can use English letters only.

## Credits

- **Anika Morshed**: the original game and the new version
- **Pritom Saha Arko**: supervisor of the 2023 project
- **iGraphics**: originally by S. M. Shahriar Nirjon, later modified by Mohammad Saifur Rahman
- **[stb_image](https://github.com/nothings/stb)**: loads the pictures
- **Fonts**: [Lilita One](https://fonts.google.com/specimen/Lilita+One) and [Nunito](https://fonts.google.com/specimen/Nunito), under the SIL Open Font License
- **Claude Code**: AI help with the code, artwork, video and this README for the 2027 version
