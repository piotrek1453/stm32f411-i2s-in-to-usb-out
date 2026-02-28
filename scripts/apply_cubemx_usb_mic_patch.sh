#!/usr/bin/env bash
set -euo pipefail

# script to regenerate USB driver code after changes with CubeMX
# make MCU USB output rather than hard-coded in lib input

ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
PATCH_FILE="$ROOT_DIR/patches/cubemx-usb-mic.patch"

if [ ! -f "$PATCH_FILE" ]; then
  echo "Patch file not found: $PATCH_FILE" >&2
  exit 1
fi

if [ ! -s "$PATCH_FILE" ]; then
  echo "Patch file is empty: $PATCH_FILE" >&2
  exit 1
fi

cd "$ROOT_DIR"

# Marker check: if patched symbols already exist, don't touch files.
if rg -q "AUDIO_IN_EP|AUDIO_IN_PACKET|USBD_AUDIO_SendPacket" \
  Middlewares/ST/STM32_USB_Device_Library/Class/AUDIO/Inc/usbd_audio.h && \
  rg -q "USBD_AUDIO_SendPacket\(|AUDIO_IN_EP" \
  Middlewares/ST/STM32_USB_Device_Library/Class/AUDIO/Src/usbd_audio.c; then
  echo "USB mic patch appears to be already applied. Nothing to do."
  exit 0
fi

# This patch is captured after CubeMX regeneration, so apply in reverse direction.
if git apply --check -R "$PATCH_FILE" >/dev/null 2>&1; then
  git apply -R "$PATCH_FILE"
  echo "Applied USB mic patch: $PATCH_FILE"
  exit 0
fi

if git apply --3way -R "$PATCH_FILE" >/dev/null 2>&1; then
  echo "Applied USB mic patch with 3-way merge: $PATCH_FILE"
  exit 0
fi

echo "Failed to apply USB mic patch: $PATCH_FILE" >&2
echo "Try: git apply --check -R $PATCH_FILE" >&2
exit 2
