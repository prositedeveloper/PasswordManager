#!/usr/bin/env bash
set -euo pipefail
directory="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="$directory/lib:${LD_LIBRARY_PATH:-}"
export QT_PLUGIN_PATH="$directory/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="$directory/plugins/platforms"
exec "$directory/PasswordManager" "$@"
