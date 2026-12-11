@echo off
REM One-click 3DS build for Windows.  Needs only Docker Desktop (https://www.docker.com/products/docker-desktop/) running.
REM Result: SD_CARD_COPY_THIS\3ds\usw\usw.3dsx   -> copy the "3ds" folder onto the root of your 3DS SD card.
cd /d "%~dp0"
docker version >nul 2>&1
if errorlevel 1 (
  echo Docker is not running. Install Docker Desktop, start it, then run this file again.
  echo No Docker? Use the GitHub method in README_3DS.txt instead - no install needed.
  pause & exit /b 1
)
docker run --rm -v "%cd%":/src -w /src devkitpro/devkitarm:latest bash -c "set -e; (dkp-pacman -Sy --noconfirm 3ds-dev || pacman -Sy --noconfirm 3ds-dev); export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM; make -f Makefile.3ds clean; make -f Makefile.3ds -j4"
if errorlevel 1 (
  echo.
  echo BUILD FAILED. Copy the FIRST red error line above and send it to Claude.
  pause & exit /b 1
)
if exist SD_CARD_COPY_THIS rmdir /s /q SD_CARD_COPY_THIS
mkdir SD_CARD_COPY_THIS\3ds\usw
copy /y usw.3dsx SD_CARD_COPY_THIS\3ds\usw\usw.3dsx >nul
echo.
echo DONE. Copy the folder  SD_CARD_COPY_THIS\3ds  onto the root of your 3DS SD card (merge when asked).
echo Then start Homebrew Launcher on the 3DS and pick "Ultimate Smash Wars".
pause
