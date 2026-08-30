#!/usr/bin/env bash
set -e
echo "=== Godot GL46 Codespace setup ==="

sudo apt-get update
sudo apt-get install -y \
  build-essential \
  scons \
  pkg-config \
  libx11-dev \
  libxcursor-dev \
  libxinerama-dev \
  libgl1-mesa-dev \
  libglu-dev \
  libasound2-dev \
  libpulse-dev \
  libudev-dev \
  libxi-dev \
  libxrandr-dev \
  libwayland-dev \
  libxkbcommon-dev \
  libwayland-egl-backend-dev \
  wayland-protocols \
  libdbus-1-dev \
  libspeechd-dev \
  fontconfig \
  libfreetype6-dev

echo "scons version: $(scons --version | head -1)"
echo "python3 version: $(python3 --version)"
echo "g++ version: $(g++ --version | head -1)"

# Cache scons to speed up rebuilds
mkdir -p /tmp/scons_cache

echo ""
echo "=== Ready ==="
echo "Build the GL46 backend with:"
echo "  scons platform=linuxbsd target=editor dev_build=yes -j\$(nproc)"
echo ""
echo "Verify the new options are registered:"
echo "  ./bin/godot.linuxbsd.editor.x86_64 --help 2>&1 | grep -E 'rendering-driver|rendering-method'"
echo "  Should list: rendering-driver opengl46, rendering-method gl_forward_plus"
