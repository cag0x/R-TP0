#!/usr/bin/env bash
# Checks the build dependencies, optionally installs them, then configures the build.
# Usage: ./bootstrap.sh [--install]
set -euo pipefail
cd "$(dirname "$0")"

# Every build tool and library the build needs; README.md lists them for people.
packages=(
    cmake ninja-build make git g++ curl                             # build basics
    mingw-w64 g++-mingw-w64-x86-64-posix mingw-w64-tools            # cross-compiler for Windows
    libvulkan-dev spirv-headers glslc                               # whisper.cpp's and llama.cpp's Vulkan backend
    nsis                                                            # Windows installer
    librsvg2-bin                                                    # rsvg-convert: the app icon from assets/logo/
    python3-pil                                                     # Pillow: the installer's images as BMP
    python3 python3-venv                                            # tools/readdump.py, tools/baseline
    python3-tk libportaudio2 libasound2-plugins                     # tools/viewer: plot window, playback
    doxygen doxygen-awesome-css cppreference-doc-en-html            # make docs: Doxygen, its theme, std:: links
)

missing=()
for p in "${packages[@]}"; do
    dpkg-query -W -f='${Status}' "$p" 2>/dev/null | grep -q 'install ok installed' || missing+=("$p")
done

if ((${#missing[@]})); then
    if [[ ${1:-} == --install ]]; then
        sudo=sudo
        [[ $(id -u) == 0 ]] && sudo=""  # root, e.g. in CI's container: no sudo there
        $sudo apt-get update && $sudo apt-get install -y "${missing[@]}"
    else
        echo "missing packages: ${missing[*]}" >&2
        echo "install them with: ./bootstrap.sh --install" >&2
        exit 1
    fi
fi

# The GPU backend uses the Vulkan runtime that the Windows graphics driver installs (checked under WSL only).
[[ -z "${WSL_DISTRO_NAME:-}" || -f /mnt/c/Windows/System32/vulkan-1.dll ]] ||
    echo "warning: vulkan-1.dll not found on Windows; install or update the GPU driver" >&2

# Pinned third-party sources (whisper.cpp, llama.cpp, miniaudio, inih, libcurl, json, inja, miniz, Unity) are git submodules.
git -C "$(dirname "$0")" submodule update --init

# The Python tools (tools/baseline, tools/viewer), in a venv inside build/.
[[ -x build/venv/bin/python ]] || python3 -m venv build/venv
build/venv/bin/pip install -q -r tools/viewer/requirements.txt -r tools/requirements-dev.txt
# The git hooks: format (clang-format, ruff) and checks before each commit; see .pre-commit-config.yaml.
[[ -e .git ]] && build/venv/bin/pre-commit install

# Under WSL, PortAudio (ALSA) reaches the speakers through WSLg's PulseAudio only with ALSA's pulse plugin set as the
# default device. That's the user's own ~/.asoundrc, so it is only suggested.
if [[ -n "${WSL_DISTRO_NAME:-}" && ! -f ~/.asoundrc ]]; then
    echo "note: for tools/viewer's sound under WSL, create ~/.asoundrc with:"
    echo "  pcm.!default { type pulse }"
    echo "  ctl.!default { type pulse }"
fi

cmake -B build -G Ninja --toolchain cmake/mingw-w64.cmake
echo "configured. build with: make build"
