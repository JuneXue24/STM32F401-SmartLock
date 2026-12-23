#!/bin/bash
set -euo pipefail

cd "$(dirname "$0")/.."
MODE="${1:-build}"
case "$MODE" in
    build|rebuild) ;;
    *) echo '[ERROR] Usage: keil-build.sh [build|rebuild]'; exit 2 ;;
esac
VM_NAME='Windows 11'
PRLCTL='/usr/local/bin/prlctl'
PS_FILE='C:\Mac\Home\Developer\SmartDoorLock\STM32F401_SmartDoorLock\scripts\keil-build.ps1'
HEX_FILE='project/Objects/stm32f041.hex'

if [ ! -x "$PRLCTL" ] || [ ! -s scripts/keil-build.ps1 ]; then
    echo '[ERROR] prlctl or local PowerShell script not found'
    exit 1
fi

echo "[INFO] Calling Windows Keil5 ($MODE)..."
if ! OUTPUT=$("$PRLCTL" exec "$VM_NAME" --current-user \
    powershell.exe -NoProfile -NonInteractive \
    -ExecutionPolicy RemoteSigned -File "$PS_FILE" -Mode "$MODE" 2>&1); then
    printf '%s\n' "$OUTPUT"
    echo '[ERROR] Windows build failed'
    exit 1
fi

printf '%s\n' "$OUTPUT"
CLEAN_OUTPUT=$(printf '%s\n' "$OUTPUT" | tr -d '\r')
if ! grep -Fxq 'KEIL_BUILD_OK' <<< "$CLEAN_OUTPUT"; then
    echo '[ERROR] Build success not confirmed'
    exit 1
fi
if [ ! -s "$HEX_FILE" ]; then
    echo '[ERROR] HEX missing or empty on Mac'
    exit 1
fi
printf '%s\n' '[OK] Keil build succeeded. No flash was performed.'
