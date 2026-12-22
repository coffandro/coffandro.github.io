set shell := ["bash", "-euo", "pipefail", "-c"]

port := "8000"

# Build the site into dist/
build:
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
    cmake --build build

# Build, then serve dist/ at http://localhost:{{port}}
serve: build
    python3 -m http.server {{port}} --bind 127.0.0.1 --directory dist

# Serve dist/ and rebuild whenever src/ or static/ changes
watch: build
    #!/usr/bin/env bash
    set -uo pipefail
    python3 -m http.server {{port}} --bind 127.0.0.1 --directory dist &
    trap 'kill $!' EXIT
    while inotifywait -qq -r -e close_write,create,delete,move src static; do
        sleep 0.1
        echo "Change detected, rebuilding..."
        just build && echo "Rebuilt." || echo "Build failed, keeping the last good dist/."
    done
