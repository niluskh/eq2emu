#!/bin/bash

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)" || exit 1
LOG_FILE="$(realpath -m -- "${LOG_FILE:-$PWD/eq2emu_install.log}")" || exit 1
# Resolve caller-supplied paths before changing the working directory.
if [[ -f "$SCRIPT_DIR/CMakeLists.txt" && -d "$SCRIPT_DIR/source/WorldServer" ]]; then
    EQ2_SOURCE_DIR="${EQ2_SOURCE_DIR:-$SCRIPT_DIR}"
fi
if [[ -n "${EQ2_SOURCE_DIR:-}" ]]; then
    EQ2_SOURCE_DIR="$(realpath -m -- "$EQ2_SOURCE_DIR")" || exit 1
    EQ2EMU_HOME_DIR="${EQ2EMU_HOME_DIR:-$(dirname -- "$EQ2_SOURCE_DIR")}"
fi
EQ2EMU_HOME_DIR="$(realpath -m -- "${EQ2EMU_HOME_DIR:-$PWD}")" || exit 1
EQ2EMU_FMT_SOURCE_DIR="$(realpath -m -- "${EQ2EMU_FMT_SOURCE_DIR:-$EQ2EMU_HOME_DIR/fmt}")" || exit 1
EQ2EMU_RECAST_SOURCE_DIR="$(realpath -m -- "${EQ2EMU_RECAST_SOURCE_DIR:-$EQ2EMU_HOME_DIR/recastnavigation}")" || exit 1
EQ2_CONTENT_DIR="$(realpath -m -- "${EQ2_CONTENT_DIR:-$EQ2EMU_HOME_DIR/eq2emu-content}")" || exit 1
EQ2_MAPS_DIR="$(realpath -m -- "${EQ2_MAPS_DIR:-$EQ2EMU_HOME_DIR/eq2emu-maps}")" || exit 1
PREMAKE5_PKG="https://github.com/premake/premake-core/releases/download/v5.0.0-beta2/premake-5.0.0-beta2-linux.tar.gz"
PREMAKE5_FILE="premake-5.0.0-beta2-linux.tar.gz"
RECAST_GIT="https://github.com/recastnavigation/recastnavigation.git"
FMT_GIT="https://github.com/fmtlib/fmt.git"
EQ2SOURCE_GIT="${EQ2SOURCE_GIT:-https://github.com/niluskh/eq2emu.git}"
EQ2CONTENT_GIT="https://github.com/emagi/eq2emu-content.git"
EQ2MAPS_GIT="https://github.com/emagi/eq2emu-maps.git"

# A standalone installer can also create a fresh checkout.
if [[ -z "${EQ2_SOURCE_DIR:-}" ]]; then
    name="${EQ2SOURCE_GIT##*/}"
    EQ2_SOURCE_DIR="$EQ2EMU_HOME_DIR/${name%.git}"
fi
SERVER_DIR="$EQ2_SOURCE_DIR/server"
if [[ "${1:-}" == --print-paths ]]; then
    printf '%s\n' "Source: $EQ2_SOURCE_DIR" "Runtime: $SERVER_DIR" \
        "fmt: $EQ2EMU_FMT_SOURCE_DIR" "Recast: $EQ2EMU_RECAST_SOURCE_DIR" \
        "Content: $EQ2_CONTENT_DIR" "Maps: $EQ2_MAPS_DIR"
    exit 0
fi

log() {
    echo "$(date +"%Y-%m-%d %H:%M:%S") - $1" | tee -a "$LOG_FILE"
}

handle_error() {
    log "ERROR: $1"
    exit 1
}

install_packages() {
    if command -v apt-get >/dev/null; then
        log "Detected Debian-based system. Using apt-get to install packages."
        sudo apt-get update
        sudo apt-get install -y git make mariadb-client automake g++ libsdl2-dev libmariadb-dev libboost-all-dev libreadline-dev cmake liblua5.4-dev lua5.4 libcrypto++-dev wget libglfw3-dev libgl1-mesa-dev libglu1-mesa-dev libglm-dev || handle_error "Failed to install packages using apt-get."
    elif command -v dnf >/dev/null; then
        log "Detected RHEL/Fedora-based system. Using dnf to install packages."
        sudo dnf install -y git make mariadb automake gcc-c++ SDL2-devel mariadb-devel boost-devel readline-devel cmake lua-devel lua crypto++-devel wget glfw-devel mesa-libGL-devel mesa-libGLU-devel glm-devel || handle_error "Failed to install packages using dnf."
    elif command -v zypper >/dev/null; then
        log "Detected SUSE-based system. Using zypper to install packages."
        sudo zypper install -y git make mariadb automake gcc-c++ libSDL2-devel libmariadb-devel boost-devel readline-devel cmake liblua5_4-devel lua5_4 libcrypto++-devel wget libglfw3-devel Mesa-libGL-devel Mesa-libGLU-devel glm-devel || handle_error "Failed to install packages using zypper."
    else
        handle_error "Unsupported Linux distribution."
    fi
}


log "Starting EQ2EMU installation..."

# Install necessary packages
install_packages

# Create the home directory
log "Creating home directory..."
mkdir -p "${EQ2EMU_HOME_DIR}" || handle_error "Failed to create home directory."
cd "${EQ2EMU_HOME_DIR}" || handle_error "Failed to navigate to home directory."

clone_if_missing() {
    local repository="$1"
    local checkout="$2"
    if [[ ! -e "$checkout/.git" ]]; then
        git clone "$repository" "$checkout" || handle_error "Failed to clone $repository."
    fi
}

if [[ ! -d "$EQ2_SOURCE_DIR/source/WorldServer" ]]; then
    clone_if_missing "$EQ2SOURCE_GIT" "$EQ2_SOURCE_DIR"
fi
[[ -d "$EQ2_SOURCE_DIR/source/WorldServer" && -d "$EQ2_SOURCE_DIR/source/LoginServer" ]] ||
    handle_error "Invalid server checkout: $EQ2_SOURCE_DIR"
clone_if_missing "$FMT_GIT" "$EQ2EMU_FMT_SOURCE_DIR"
clone_if_missing "$RECAST_GIT" "$EQ2EMU_RECAST_SOURCE_DIR"

# Download and install premake5
log "Downloading premake5..."
wget ${PREMAKE5_PKG} || handle_error "Failed to download premake5."
log "Extracting premake5..."
tar -xzvf ${PREMAKE5_FILE} || handle_error "Failed to extract premake5."

cp premake5 "$EQ2EMU_RECAST_SOURCE_DIR/RecastDemo" || handle_error "Failed to copy premake5 to RecastDemo."

# Compile Recast
log "Compiling Recast..."
cd "$EQ2EMU_RECAST_SOURCE_DIR/RecastDemo" || handle_error "Failed to navigate to RecastDemo."
./premake5 gmake2 || handle_error "Failed to generate makefiles with premake5."
cd Build/gmake2 || handle_error "Failed to navigate to Build/gmake2."
make || handle_error "Failed to compile Recast."

# Build this checkout without pulling or rewriting its Makefiles.
export EQ2EMU_FMT_SOURCE_DIR EQ2EMU_RECAST_SOURCE_DIR
for target in LoginServer WorldServer; do
    make -C "$EQ2_SOURCE_DIR/source/$target" clean || handle_error "Failed to clean $target."
    make -C "$EQ2_SOURCE_DIR/source/$target" -j"$(nproc)" || handle_error "Failed to compile $target."
done
cp "$EQ2_SOURCE_DIR/source/LoginServer/login" "$EQ2_SOURCE_DIR/source/WorldServer/eq2world" "$SERVER_DIR/" ||
    handle_error "Failed to copy server executables."
cd "$EQ2EMU_HOME_DIR" || handle_error "Failed to return to the dependency directory."

# Clone EQ2 content and maps
log "Cloning EQ2 content and maps..."
clone_if_missing "$EQ2CONTENT_GIT" "$EQ2_CONTENT_DIR"
clone_if_missing "$EQ2MAPS_GIT" "$EQ2_MAPS_DIR"

# Copy content and maps to server
log "Copying content and maps to server..."
cd "$EQ2_CONTENT_DIR" || handle_error "Failed to navigate to eq2emu-content directory."
cp -r ItemScripts Quests RegionScripts SpawnScripts Spells ZoneScripts PlayerScripts "$SERVER_DIR/" || handle_error "Failed to copy content scripts."

cd "$EQ2_MAPS_DIR" || handle_error "Failed to navigate to eq2emu-maps directory."
cp -r Maps Regions "$SERVER_DIR/" || handle_error "Failed to copy maps."

log "EQ2EMU installation completed successfully."
