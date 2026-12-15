#!/bin/bash
# ESP-IDF environment setup for macOS.
# Use it by sourcing (don't run it):   . ./myidf-mac.sh

export IDF_PATH="$HOME/esp/esp-idf"
export IDF_TOOLS_PATH="$HOME/.espressif"

if [ ! -f "$IDF_PATH/export.sh" ]; then
    echo "ESP-IDF not found at $IDF_PATH"
    echo "Install it first, or edit IDF_PATH in this file."
    return 1 2>/dev/null || exit 1
fi

. "$IDF_PATH/export.sh"