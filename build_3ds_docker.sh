#!/bin/sh
# One-command 3DS build for Linux / macOS / WSL.  Needs only Docker.   Usage:  sh build_3ds_docker.sh
# Result: ./SD_CARD_COPY_THIS/3ds/usw/usw.3dsx   (copy the "3ds" folder onto your SD card)
set -e
cd "$(dirname "$0")"
docker run --rm -v "$PWD":/src -w /src devkitpro/devkitarm:latest bash -c '
  set -e
  (dkp-pacman -Sy --noconfirm 3ds-dev || pacman -Sy --noconfirm 3ds-dev)
  export DEVKITPRO=/opt/devkitpro DEVKITARM=/opt/devkitpro/devkitARM
  make -f Makefile.3ds clean && make -f Makefile.3ds -j4
'
rm -rf SD_CARD_COPY_THIS && mkdir -p SD_CARD_COPY_THIS/3ds/usw
cp usw.3dsx SD_CARD_COPY_THIS/3ds/usw/usw.3dsx
echo
echo "DONE. Copy the folder  SD_CARD_COPY_THIS/3ds  onto the root of your 3DS SD card (merge when asked)."
echo "Then start Homebrew Launcher on the 3DS and pick \"Ultimate Smash Wars\"."
