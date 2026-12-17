## About

This project turns a folder on your Windows PC into an infinite gallery inspired by the [digital Library of Babel](https://libraryofbabel.info/).

Every folder holds 3364 two-character subfolders and a single `image.bmp`, a 1280×1720 picture. The folder names along the path are the image's seed: the same path always gives the same image, so a short path like `RH\%7\XD\image.bmp` is enough to find a picture again.

It uses the Windows [Projected File System](https://learn.microsoft.com/en-us/windows/win32/projfs/projected-file-system) (ProjFS), so folders and images are generated on demand as Explorer opens them.

## Requirements

- Windows 10 (1809) or later.
- ProjFS turned on. Run this once from an **administrator** PowerShell:
  ```powershell
  Enable-WindowsOptionalFeature -Online -FeatureName Client-ProjFS -NoRestart
  ```
- A C compiler: Visual Studio (Build Tools) or MinGW-w64 (for example `winget install BrechtSanders.WinLibs.POSIX.UCRT`).

## Building

With CMake:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

Or directly:

```powershell
gcc -O2 -municode src\babel.c -o babel.exe     # MinGW
cl /O2 src\babel.c                             # Visual Studio developer prompt
```

## Usage

```powershell
babel mount C:\Babel
```

Open `C:\Babel` in Explorer and explore. Press Ctrl+C in the terminal to close the library. Run the same command again later to reopen it.

Windows keeps the folders and files you have opened as a cache inside the folder. To reset it, close the library and delete the folder.

## Babel Swipe

[`docs/index.html`](docs/index.html) is a web page, servable with GitHub Pages, that shows random images from the library. Press → to like an image and ← to pass on it. The ticker across the top keeps count, and your likes are saved in the browser.

Click the folder button under the image (amber while nothing is being saved) and choose your clone of this repo to keep a `likes.txt` there with the path of every image you liked. To open one, mount the library and append the path to the folder you mounted:

```powershell
start 'C:\Babel\RH\%7\XD\image.bmp'
```

The page and `babel.exe` generate byte-identical images from the same path.

The page remembers the folder between visits; Edge may ask you to allow access again with one click.

Progress (images viewed, likes and the milestones in the table below) is kept in [`progress.json`](progress.json) in this repo and shared with the headless auto check. The page reads it on load and every 10 minutes, jumping ahead if the auto check has viewed further. To let the page commit its own progress too (at each like and each 10,000 images viewed), click **connect GitHub** under the image and paste a [fine-grained token](https://github.com/settings/personal-access-tokens/new) limited to this repository with **Contents: Read and write**. The token stays in that browser only. Run `git pull` to bring progress into your clone.

### Auto check

The **Manual | Auto check** switch under the buttons hands swiping over to a quick checker in the page. It swipes left on images that are plain random noise and right on anything with structure, at about 6 images a second, until you switch back to Manual. An image counts as noise when neighbouring pixels are uncorrelated and it doesn't compress. Kept images are saved to `saved_images\<n>_image.bmp` in the chosen folder, the same file `babel mount` serves. Every image here comes from a random-number generator, so expect it to swipe left essentially forever.

### Headless auto check

The [Auto check workflow](.github/workflows/auto-check.yml) runs the same checker on GitHub Actions without the page open: every 6 hours it checks for about 5 hours 40 minutes (around 150,000 images), continuing from `progress.json` and committing it with the README table at each milestone. Kept images are recorded by path in `progress.json`'s `likes`, not saved as files; open one with `babel mount` as above. Start a run by hand from the repo's **Actions** tab with **Run workflow**.

## Progress

<!-- progress:start -->
| Viewed | Liked | Passed | Like rate |
|---:|---:|---:|---:|
| 10,000 | 0 | 10,000 | 0.0% |
| 20,000 | 0 | 20,000 | 0.0% |
| 30,000 | 0 | 30,000 | 0.0% |
| 40,000 | 0 | 40,000 | 0.0% |
| 50,000 | 0 | 50,000 | 0.0% |
| 60,000 | 0 | 60,000 | 0.0% |
| 70,000 | 0 | 70,000 | 0.0% |
| 80,000 | 0 | 80,000 | 0.0% |
| 90,000 | 0 | 90,000 | 0.0% |
| 100,000 | 0 | 100,000 | 0.0% |
| 110,000 | 0 | 110,000 | 0.0% |
| 120,000 | 0 | 120,000 | 0.0% |
| 130,000 | 0 | 130,000 | 0.0% |
| 140,000 | 0 | 140,000 | 0.0% |
| 150,000 | 0 | 150,000 | 0.0% |
| 160,000 | 0 | 160,000 | 0.0% |
| 170,000 | 0 | 170,000 | 0.0% |
| 180,000 | 0 | 180,000 | 0.0% |
| 190,000 | 0 | 190,000 | 0.0% |
| 200,000 | 0 | 200,000 | 0.0% |
| 210,000 | 0 | 210,000 | 0.0% |
| 220,000 | 0 | 220,000 | 0.0% |
| 230,000 | 0 | 230,000 | 0.0% |
| 240,000 | 0 | 240,000 | 0.0% |
| 250,000 | 0 | 250,000 | 0.0% |
| 260,000 | 0 | 260,000 | 0.0% |
| 270,000 | 0 | 270,000 | 0.0% |
| 280,000 | 0 | 280,000 | 0.0% |
| 290,000 | 0 | 290,000 | 0.0% |
| 300,000 | 0 | 300,000 | 0.0% |
| 310,000 | 0 | 310,000 | 0.0% |
| 320,000 | 0 | 320,000 | 0.0% |
| 330,000 | 0 | 330,000 | 0.0% |
| 340,000 | 0 | 340,000 | 0.0% |
| 350,000 | 0 | 350,000 | 0.0% |
| 360,000 | 0 | 360,000 | 0.0% |
| 370,000 | 0 | 370,000 | 0.0% |
| 380,000 | 0 | 380,000 | 0.0% |
| 390,000 | 0 | 390,000 | 0.0% |
| 400,000 | 0 | 400,000 | 0.0% |
| 410,000 | 0 | 410,000 | 0.0% |
| 420,000 | 0 | 420,000 | 0.0% |
| 430,000 | 0 | 430,000 | 0.0% |
| 440,000 | 0 | 440,000 | 0.0% |
| 450,000 | 0 | 450,000 | 0.0% |
| 460,000 | 0 | 460,000 | 0.0% |
| 470,000 | 0 | 470,000 | 0.0% |
| 480,000 | 0 | 480,000 | 0.0% |
| 490,000 | 0 | 490,000 | 0.0% |
| 500,000 | 0 | 500,000 | 0.0% |
| 510,000 | 0 | 510,000 | 0.0% |
| 520,000 | 0 | 520,000 | 0.0% |
| 530,000 | 0 | 530,000 | 0.0% |
| 540,000 | 0 | 540,000 | 0.0% |
| 550,000 | 0 | 550,000 | 0.0% |
| 560,000 | 0 | 560,000 | 0.0% |
| 570,000 | 0 | 570,000 | 0.0% |
| 580,000 | 0 | 580,000 | 0.0% |
| 590,000 | 0 | 590,000 | 0.0% |
| 600,000 | 0 | 600,000 | 0.0% |
| 610,000 | 0 | 610,000 | 0.0% |
| 620,000 | 0 | 620,000 | 0.0% |
| 630,000 | 0 | 630,000 | 0.0% |
| 640,000 | 0 | 640,000 | 0.0% |
| 650,000 | 0 | 650,000 | 0.0% |
| 660,000 | 0 | 660,000 | 0.0% |
| 670,000 | 0 | 670,000 | 0.0% |
| 680,000 | 0 | 680,000 | 0.0% |
| 690,000 | 0 | 690,000 | 0.0% |
| 700,000 | 0 | 700,000 | 0.0% |
| 710,000 | 0 | 710,000 | 0.0% |
| 720,000 | 0 | 720,000 | 0.0% |
| 730,000 | 0 | 730,000 | 0.0% |
| 740,000 | 0 | 740,000 | 0.0% |
| 750,000 | 0 | 750,000 | 0.0% |
| 760,000 | 0 | 760,000 | 0.0% |
| 770,000 | 0 | 770,000 | 0.0% |
| 780,000 | 0 | 780,000 | 0.0% |
| 790,000 | 0 | 790,000 | 0.0% |
| 800,000 | 0 | 800,000 | 0.0% |
| 810,000 | 0 | 810,000 | 0.0% |
| 820,000 | 0 | 820,000 | 0.0% |
| 830,000 | 0 | 830,000 | 0.0% |
| 840,000 | 0 | 840,000 | 0.0% |
| 850,000 | 0 | 850,000 | 0.0% |
| 860,000 | 0 | 860,000 | 0.0% |
| 870,000 | 0 | 870,000 | 0.0% |
| 880,000 | 0 | 880,000 | 0.0% |
| 890,000 | 0 | 890,000 | 0.0% |
| 900,000 | 0 | 900,000 | 0.0% |
| 910,000 | 0 | 910,000 | 0.0% |
| 920,000 | 0 | 920,000 | 0.0% |
| 930,000 | 0 | 930,000 | 0.0% |
| 940,000 | 0 | 940,000 | 0.0% |
| 950,000 | 0 | 950,000 | 0.0% |
| 960,000 | 0 | 960,000 | 0.0% |
| 970,000 | 0 | 970,000 | 0.0% |
| 980,000 | 0 | 980,000 | 0.0% |
| 990,000 | 0 | 990,000 | 0.0% |
| 1,000,000 | 0 | 1,000,000 | 0.0% |
| 1,010,000 | 0 | 1,010,000 | 0.0% |
| 1,020,000 | 0 | 1,020,000 | 0.0% |
| 1,030,000 | 0 | 1,030,000 | 0.0% |
| 1,040,000 | 0 | 1,040,000 | 0.0% |
| 1,050,000 | 0 | 1,050,000 | 0.0% |
| 1,060,000 | 0 | 1,060,000 | 0.0% |
| 1,070,000 | 0 | 1,070,000 | 0.0% |
| 1,080,000 | 0 | 1,080,000 | 0.0% |
| 1,090,000 | 0 | 1,090,000 | 0.0% |
| 1,100,000 | 0 | 1,100,000 | 0.0% |
| 1,110,000 | 0 | 1,110,000 | 0.0% |
| 1,120,000 | 0 | 1,120,000 | 0.0% |
| 1,130,000 | 0 | 1,130,000 | 0.0% |
| 1,140,000 | 0 | 1,140,000 | 0.0% |
| 1,150,000 | 0 | 1,150,000 | 0.0% |
| 1,160,000 | 0 | 1,160,000 | 0.0% |
| 1,170,000 | 0 | 1,170,000 | 0.0% |
| 1,180,000 | 0 | 1,180,000 | 0.0% |
| 1,190,000 | 0 | 1,190,000 | 0.0% |
| 1,200,000 | 0 | 1,200,000 | 0.0% |
| 1,210,000 | 0 | 1,210,000 | 0.0% |
| 1,220,000 | 0 | 1,220,000 | 0.0% |
| 1,230,000 | 0 | 1,230,000 | 0.0% |
| 1,240,000 | 0 | 1,240,000 | 0.0% |
| 1,250,000 | 0 | 1,250,000 | 0.0% |
| 1,260,000 | 0 | 1,260,000 | 0.0% |
| 1,270,000 | 0 | 1,270,000 | 0.0% |
| 1,280,000 | 0 | 1,280,000 | 0.0% |
| 1,290,000 | 0 | 1,290,000 | 0.0% |
| 1,300,000 | 0 | 1,300,000 | 0.0% |
| 1,310,000 | 0 | 1,310,000 | 0.0% |
| 1,320,000 | 0 | 1,320,000 | 0.0% |
| 1,330,000 | 0 | 1,330,000 | 0.0% |
| 1,340,000 | 0 | 1,340,000 | 0.0% |
| 1,350,000 | 0 | 1,350,000 | 0.0% |
| 1,360,000 | 0 | 1,360,000 | 0.0% |
| 1,370,000 | 0 | 1,370,000 | 0.0% |
| 1,380,000 | 0 | 1,380,000 | 0.0% |
| 1,390,000 | 0 | 1,390,000 | 0.0% |
| 1,400,000 | 0 | 1,400,000 | 0.0% |
| 1,410,000 | 0 | 1,410,000 | 0.0% |
| 1,420,000 | 0 | 1,420,000 | 0.0% |
| 1,430,000 | 0 | 1,430,000 | 0.0% |
| 1,440,000 | 0 | 1,440,000 | 0.0% |
| 1,450,000 | 0 | 1,450,000 | 0.0% |
| 1,460,000 | 0 | 1,460,000 | 0.0% |
| 1,470,000 | 0 | 1,470,000 | 0.0% |
| 1,480,000 | 0 | 1,480,000 | 0.0% |
| 1,490,000 | 0 | 1,490,000 | 0.0% |
| 1,500,000 | 0 | 1,500,000 | 0.0% |
| 1,510,000 | 0 | 1,510,000 | 0.0% |
| 1,520,000 | 0 | 1,520,000 | 0.0% |
| 1,530,000 | 0 | 1,530,000 | 0.0% |
| 1,540,000 | 0 | 1,540,000 | 0.0% |
| 1,550,000 | 0 | 1,550,000 | 0.0% |
| 1,560,000 | 0 | 1,560,000 | 0.0% |
| 1,570,000 | 0 | 1,570,000 | 0.0% |
| 1,580,000 | 0 | 1,580,000 | 0.0% |
| 1,590,000 | 0 | 1,590,000 | 0.0% |
| 1,600,000 | 0 | 1,600,000 | 0.0% |
| 1,610,000 | 0 | 1,610,000 | 0.0% |
| 1,620,000 | 0 | 1,620,000 | 0.0% |
| 1,630,000 | 0 | 1,630,000 | 0.0% |
| 1,640,000 | 0 | 1,640,000 | 0.0% |
| 1,650,000 | 0 | 1,650,000 | 0.0% |
| 1,660,000 | 0 | 1,660,000 | 0.0% |
| 1,670,000 | 0 | 1,670,000 | 0.0% |
| 1,680,000 | 0 | 1,680,000 | 0.0% |
| 1,690,000 | 0 | 1,690,000 | 0.0% |
| 1,700,000 | 0 | 1,700,000 | 0.0% |
| 1,710,000 | 0 | 1,710,000 | 0.0% |
| 1,720,000 | 0 | 1,720,000 | 0.0% |
| 1,730,000 | 0 | 1,730,000 | 0.0% |
| 1,740,000 | 0 | 1,740,000 | 0.0% |
| 1,750,000 | 0 | 1,750,000 | 0.0% |
| 1,760,000 | 0 | 1,760,000 | 0.0% |
| 1,770,000 | 0 | 1,770,000 | 0.0% |
| 1,780,000 | 0 | 1,780,000 | 0.0% |
| 1,790,000 | 0 | 1,790,000 | 0.0% |
| 1,800,000 | 0 | 1,800,000 | 0.0% |
| 1,810,000 | 0 | 1,810,000 | 0.0% |
| 1,820,000 | 0 | 1,820,000 | 0.0% |
| 1,830,000 | 0 | 1,830,000 | 0.0% |
| 1,840,000 | 0 | 1,840,000 | 0.0% |
| 1,850,000 | 0 | 1,850,000 | 0.0% |
| 1,860,000 | 0 | 1,860,000 | 0.0% |
| 1,870,000 | 0 | 1,870,000 | 0.0% |
| 1,880,000 | 0 | 1,880,000 | 0.0% |
| 1,890,000 | 0 | 1,890,000 | 0.0% |
| 1,900,000 | 0 | 1,900,000 | 0.0% |
| 1,910,000 | 0 | 1,910,000 | 0.0% |
| 1,920,000 | 0 | 1,920,000 | 0.0% |
| 1,930,000 | 0 | 1,930,000 | 0.0% |
| 1,940,000 | 0 | 1,940,000 | 0.0% |
| 1,950,000 | 0 | 1,950,000 | 0.0% |
| 1,960,000 | 0 | 1,960,000 | 0.0% |
| 1,970,000 | 0 | 1,970,000 | 0.0% |
| 1,980,000 | 0 | 1,980,000 | 0.0% |
| 1,990,000 | 0 | 1,990,000 | 0.0% |
| 2,000,000 | 0 | 2,000,000 | 0.0% |
| 2,010,000 | 0 | 2,010,000 | 0.0% |
| 2,020,000 | 0 | 2,020,000 | 0.0% |
| 2,030,000 | 0 | 2,030,000 | 0.0% |
| 2,040,000 | 0 | 2,040,000 | 0.0% |
| 2,050,000 | 0 | 2,050,000 | 0.0% |
| 2,060,000 | 0 | 2,060,000 | 0.0% |
| 2,070,000 | 0 | 2,070,000 | 0.0% |
| 2,080,000 | 0 | 2,080,000 | 0.0% |
| 2,090,000 | 0 | 2,090,000 | 0.0% |
| 2,100,000 | 0 | 2,100,000 | 0.0% |
| 2,110,000 | 0 | 2,110,000 | 0.0% |
| 2,120,000 | 0 | 2,120,000 | 0.0% |
| 2,130,000 | 0 | 2,130,000 | 0.0% |
| 2,140,000 | 0 | 2,140,000 | 0.0% |
| 2,150,000 | 0 | 2,150,000 | 0.0% |
| 2,160,000 | 0 | 2,160,000 | 0.0% |
| 2,170,000 | 0 | 2,170,000 | 0.0% |
| 2,180,000 | 0 | 2,180,000 | 0.0% |
| 2,190,000 | 0 | 2,190,000 | 0.0% |
| 2,200,000 | 0 | 2,200,000 | 0.0% |
| 2,210,000 | 0 | 2,210,000 | 0.0% |
| 2,220,000 | 0 | 2,220,000 | 0.0% |
| 2,230,000 | 0 | 2,230,000 | 0.0% |
| 2,240,000 | 0 | 2,240,000 | 0.0% |
| 2,250,000 | 0 | 2,250,000 | 0.0% |
| 2,260,000 | 0 | 2,260,000 | 0.0% |
| 2,270,000 | 0 | 2,270,000 | 0.0% |
| 2,280,000 | 0 | 2,280,000 | 0.0% |
| 2,290,000 | 0 | 2,290,000 | 0.0% |
| 2,300,000 | 0 | 2,300,000 | 0.0% |
| 2,310,000 | 0 | 2,310,000 | 0.0% |
| 2,320,000 | 0 | 2,320,000 | 0.0% |
| 2,330,000 | 0 | 2,330,000 | 0.0% |
| 2,340,000 | 0 | 2,340,000 | 0.0% |
| 2,350,000 | 0 | 2,350,000 | 0.0% |
| 2,360,000 | 0 | 2,360,000 | 0.0% |
| 2,370,000 | 0 | 2,370,000 | 0.0% |
| 2,380,000 | 0 | 2,380,000 | 0.0% |
| 2,390,000 | 0 | 2,390,000 | 0.0% |
| 2,400,000 | 0 | 2,400,000 | 0.0% |
| 2,410,000 | 0 | 2,410,000 | 0.0% |
| 2,420,000 | 0 | 2,420,000 | 0.0% |
| 2,430,000 | 0 | 2,430,000 | 0.0% |
| 2,440,000 | 0 | 2,440,000 | 0.0% |
| 2,450,000 | 0 | 2,450,000 | 0.0% |
| 2,460,000 | 0 | 2,460,000 | 0.0% |
| 2,470,000 | 0 | 2,470,000 | 0.0% |
| 2,480,000 | 0 | 2,480,000 | 0.0% |
| 2,490,000 | 0 | 2,490,000 | 0.0% |
| 2,500,000 | 0 | 2,500,000 | 0.0% |
| 2,510,000 | 0 | 2,510,000 | 0.0% |
| 2,520,000 | 0 | 2,520,000 | 0.0% |
| 2,530,000 | 0 | 2,530,000 | 0.0% |
| 2,540,000 | 0 | 2,540,000 | 0.0% |
| 2,550,000 | 0 | 2,550,000 | 0.0% |
| 2,560,000 | 0 | 2,560,000 | 0.0% |
| 2,570,000 | 0 | 2,570,000 | 0.0% |
| 2,580,000 | 0 | 2,580,000 | 0.0% |
| 2,590,000 | 0 | 2,590,000 | 0.0% |
| 2,600,000 | 0 | 2,600,000 | 0.0% |
| 2,610,000 | 0 | 2,610,000 | 0.0% |
| 2,620,000 | 0 | 2,620,000 | 0.0% |
| 2,630,000 | 0 | 2,630,000 | 0.0% |
| 2,640,000 | 0 | 2,640,000 | 0.0% |
| 2,650,000 | 0 | 2,650,000 | 0.0% |
| 2,660,000 | 0 | 2,660,000 | 0.0% |
| 2,670,000 | 0 | 2,670,000 | 0.0% |
<!-- progress:end -->

## Credits

Based on the ESP32-S3 USB version of this project, which was loosely built on top of RigoLigoRLC's work on [esp32s3-tusb-mtp](https://github.com/RigoLigoRLC/esp32s3-tusb-mtp).
