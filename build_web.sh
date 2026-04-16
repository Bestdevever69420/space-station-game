#!/bin/bash
# Build script for Emscripten web build of Station Debris
# Run: source ~/emsdk/emsdk_env.sh && ./build_web.sh

set -e

# Ensure Emscripten is available
if ! command -v emcc &> /dev/null; then
    echo "Error: emcc not found. Run: source ~/emsdk/emsdk_env.sh"
    exit 1
fi

echo "=== Building Station Debris for Web ==="

BUILD_DIR="build_web"
mkdir -p "$BUILD_DIR"

# Copy font file into the build directory (Emscripten serves files from here)
cp unifont.otf "$BUILD_DIR/"

# Compile with Emscripten
emcc \
    src/main.cpp \
    src/game.cpp \
    src/renderer.cpp \
    src/entities.cpp \
    src/audio.cpp \
    -I. \
    -Isrc \
    -std=c++17 \
    -DENABLE_AUDIO=1 \
    -O2 \
    -s USE_SDL=2 \
    -s USE_SDL_TTF=2 \
    -s USE_SDL_MIXER=2 \
    -s SDL2_IMAGE_FORMATS=[] \
    --preload-file unifont.otf \
    --shell-file web_shell.html \
    -s ALLOW_MEMORY_GROWTH=1 \
    -s INITIAL_MEMORY=33554432 \
    -s MAXIMUM_MEMORY=134217728 \
    -s EXPORTED_RUNTIME_METHODS="['ccall','cwrap']" \
    -s SINGLE_FILE=0 \
    -s USE_WEBGL2=0 \
    -o "$BUILD_DIR/index.html"

echo ""
echo "=== Build complete! ==="
echo "Output in: $BUILD_DIR/"
echo ""
echo "To test locally, run:"
echo "  cd $BUILD_DIR && python3 -m http.server 8080"
echo "  Then open http://localhost:8080 in your browser"
echo ""
echo "To deploy, upload the contents of $BUILD_DIR/ to any static hosting."
