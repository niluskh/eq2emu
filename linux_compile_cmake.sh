#!/bin/bash

LOG_FILE="${LOG_FILE:-$(pwd)/eq2emu_install.log}"
EQ2EMU_HOME_DIR="${EQ2EMU_HOME_DIR:-/home/eq2emu}"
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
RECAST_GIT="https://github.com/recastnavigation/recastnavigation.git"
FMT_GIT="https://github.com/fmtlib/fmt.git"
EQ2SOURCE_GIT="https://github.com/emagi/eq2emu.git"
EQ2CONTENT_GIT="https://github.com/emagi/eq2emu-content.git"
EQ2MAPS_GIT="https://github.com/emagi/eq2emu-maps.git"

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
        sudo apt-get update || handle_error "Failed to update package lists."
        sudo apt-get install -y git mariadb-client g++ cmake ninja-build pkg-config libmariadb-dev libboost-all-dev liblua5.4-dev libssl-dev zlib1g-dev libglm-dev || handle_error "Failed to install packages using apt-get."
    elif command -v dnf >/dev/null; then
        log "Detected RHEL/Fedora-based system. Using dnf to install packages."
        sudo dnf install -y git mariadb gcc-c++ cmake ninja-build pkgconf-pkg-config mariadb-connector-c-devel boost-devel lua-devel openssl-devel zlib-devel glm-devel || handle_error "Failed to install packages using dnf."
    elif command -v zypper >/dev/null; then
        log "Detected SUSE-based system. Using zypper to install packages."
        sudo zypper install -y git mariadb gcc-c++ cmake ninja pkg-config libmariadb-devel boost-devel lua54-devel libopenssl-devel zlib-devel glm-devel || handle_error "Failed to install packages using zypper."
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
EQ2EMU_HOME_DIR="$(pwd)"

clone_if_missing() {
    local repository="$1"
    local checkout="$2"
    if [[ ! -e "$checkout/.git" ]]; then
        git clone "$repository" "$checkout" || handle_error "Failed to clone $repository."
    fi
}

log "Preparing EQ2EMU source and dependencies..."
if [[ -f "$SCRIPT_DIR/CMakeLists.txt" && -d "$SCRIPT_DIR/source/WorldServer" ]]; then
    EQ2_SOURCE_DIR="$SCRIPT_DIR"
else
    EQ2_SOURCE_DIR="$(pwd)/eq2emu"
    clone_if_missing "$EQ2SOURCE_GIT" "$EQ2_SOURCE_DIR"
fi
clone_if_missing "$FMT_GIT" fmt
clone_if_missing "$RECAST_GIT" recastnavigation

log "Building Login and WorldServer with CMake..."
BUILD_DIR="$EQ2_SOURCE_DIR/build/installer"
SERVER_DIR="$EQ2_SOURCE_DIR/server"
cmake -S "$EQ2_SOURCE_DIR" -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DEQ2EMU_FMT_SOURCE_DIR="$(pwd)/fmt" \
    -DEQ2EMU_RECAST_SOURCE_DIR="$(pwd)/recastnavigation" || handle_error "CMake configuration failed."
cmake --build "$BUILD_DIR" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-$(nproc)}" \
    || handle_error "Failed to build EQ2EMU."
cmake --install "$BUILD_DIR" --prefix "$SERVER_DIR" || handle_error "Failed to install EQ2EMU binaries."

# Clone EQ2 content and maps
log "Cloning EQ2 content and maps..."
clone_if_missing "$EQ2CONTENT_GIT" eq2emu-content
clone_if_missing "$EQ2MAPS_GIT" eq2emu-maps

# Copy content and maps to server
log "Copying content and maps to server..."
cd "${EQ2EMU_HOME_DIR}/eq2emu-content" || handle_error "Failed to navigate to eq2emu-content directory."
cp -r ItemScripts Quests RegionScripts SpawnScripts Spells ZoneScripts PlayerScripts "$SERVER_DIR/" || handle_error "Failed to copy content scripts."

cd "${EQ2EMU_HOME_DIR}/eq2emu-maps" || handle_error "Failed to navigate to eq2emu-maps directory."
cp -r Maps Regions "$SERVER_DIR/" || handle_error "Failed to copy maps."

log "EQ2EMU installation completed successfully."
