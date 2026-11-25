#!/usr/bin/env bash
set -euo pipefail
directory="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="$directory/lib:${LD_LIBRARY_PATH:-}"
export QT_PLUGIN_PATH="$directory/plugins"
exec "$directory/PasswordManager" "$@"
