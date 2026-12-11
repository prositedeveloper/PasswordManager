#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 <PasswordManager executable> <destination>" >&2
    exit 2
fi

source_executable="$(realpath "$1")"
destination="$(realpath -m "$2")"

if ! command -v qtpaths6 >/dev/null 2>&1; then
    echo "qtpaths6 is required for Linux deployment" >&2
    exit 1
fi

qt_lib_dir="$(qtpaths6 --query QT_INSTALL_LIBS)"
qt_plugin_dir="$(qtpaths6 --query QT_INSTALL_PLUGINS)"

mkdir -p "$destination/lib" "$destination/plugins"
cp -f "$source_executable" "$destination/PasswordManager"
chmod +x "$destination/PasswordManager"

cp -L "$qt_lib_dir"/libQt6Core.so* "$destination/lib/"
cp -L "$qt_lib_dir"/libQt6Gui.so* "$destination/lib/"
cp -L "$qt_lib_dir"/libQt6Network.so* "$destination/lib/"
cp -L "$qt_lib_dir"/libQt6Sql.so* "$destination/lib/"
cp -L "$qt_lib_dir"/libQt6Widgets.so* "$destination/lib/"

for plugin in generic iconengines imageformats networkinformation platforms sqldrivers styles tls; do
    if [[ -d "$qt_plugin_dir/$plugin" ]]; then
        cp -a "$qt_plugin_dir/$plugin" "$destination/plugins/"
    fi
done

cat > "$destination/run.sh" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
directory="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export LD_LIBRARY_PATH="$directory/lib:${LD_LIBRARY_PATH:-}"
export QT_PLUGIN_PATH="$directory/plugins"
exec "$directory/PasswordManager" "$@"
EOF
chmod +x "$destination/run.sh"

cat > "$destination/README.txt" <<'EOF'
PasswordManager v1.0 — Linux

Run:
  ./run.sh

The directory contains the application, Qt runtime libraries and Qt plugins.
EOF
