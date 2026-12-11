ULTIMATE SMASH WARS - NEW 3DS XL INSTALL GUIDE
=============================================
IMPORTANT: I could not compile this in my environment (no devkitPro there), so the first
build on your side is its first real test. If a step fails, send the FIRST error line to Claude.

WHAT YOU NEED ON THE 3DS
  - A New 3DS XL with homebrew (Luma3DS custom firmware + Homebrew Launcher). Guide: https://3ds.hacks.guide
  - For SOUND: a DSP firmware dump at  sd:/3ds/dspfirm.cdc  (Rosalina: hold L+Down+Select, or run the
    "DSP1" homebrew once). Without it the game runs silently.

THREE WAYS TO GET usw.3dsx  (pick one)

A) GitHub, nothing to install (easiest)
   1. Make a free GitHub account, create a new repository, upload the whole unzipped "lsw" folder.
      Make sure the hidden ".github" folder goes up too (drag-and-drop the folder, or use GitHub Desktop).
   2. Open the repo's "Actions" tab -> "Build 3DS" -> "Run workflow" (it also runs on every upload).
   3. When it turns green (about 5 min), open the run, download the "usw-3ds" artifact, unzip it.
      It contains  3ds/usw/usw.3dsx.

B) Docker (Windows, Mac, Linux)
   Windows: install Docker Desktop, start it, double-click BUILD_3DS_WINDOWS.bat
   Mac/Linux:  sh build_3ds_docker.sh
   Output: SD_CARD_COPY_THIS/3ds/usw/usw.3dsx

C) Native devkitPro
   Install devkitPro (https://devkitpro.org/wiki/Getting_Started), then in its shell:
     dkp-pacman -S 3ds-dev
     make -f Makefile.3ds
   Output: usw.3dsx in this folder.

PUT IT ON THE 3DS
  1. Copy the "3ds" folder (containing lsw/usw.3dsx) to the ROOT of the SD card, merging folders.
     Final path:  sd:/3ds/usw/usw.3dsx
  2. Turn the 3DS on, open the Homebrew Launcher (Luma: hold Select while booting, or use the
     launcher entry), choose "Ultimate Smash Wars".
  3. Optional: run it in the Citra emulator first (File -> Load File -> usw.3dsx) to test.

CONTROLS (3DS)
  Circle Pad / D-Pad move   A attack   B special   X or Y jump   L or R shield   START pause
  Touch screen: tap menu buttons.  One human player vs CPU (levels 1-9).

IF IT CRASHES OR SHOWS A BLACK SCREEN
  - Tell Claude the exact moment (title, menu, loading a match) and any error text on screen.
  - Out-of-memory? Try closing other homebrew first; the New 3DS XL has the most room.
