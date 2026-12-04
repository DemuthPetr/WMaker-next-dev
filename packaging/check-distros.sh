#!/bin/bash
# Builds and tests the checked-out commit of WMaker-Next (compositor, panel,
# settings tool) in podman containers of several distributions.
#
#   packaging/check-distros.sh              # all: arch debian ubuntu fedora opensuse
#   packaging/check-distros.sh fedora       # just one (or several)
#   packaging/check-distros.sh --refresh    # re-create the images with the build packages
#
# Each distribution's packages are installed once, into a local image
# (localhost/wmaker-next-check-<name>). Logs: ~/.cache/wmaker-next-check/.
# Uncommitted changes are not included: commit first.
set -u

REPO="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)" || exit 1
LOGS="${XDG_CACHE_HOME:-$HOME/.cache}/wmaker-next-check"

# Per distribution: base image, and the command installing the build packages.
declare -A IMAGE INSTALL
IMAGE[arch]=docker.io/library/archlinux:latest
INSTALL[arch]="pacman -Syu --noconfirm --needed base-devel cmake git cairo glib2 libinput libxcb \
  libxkbcommon libxdg-basedir librsvg wayland wayland-protocols wlroots0.20 xorg-xwayland \
  layer-shell-qt python qt6-base qt6-wayland desktop-file-utils"

IMAGE[debian]=docker.io/library/debian:trixie
INSTALL[debian]="apt-get update && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
  build-essential cmake git pkg-config ca-certificates bison flex libncurses-dev libcairo2-dev libinput-dev libxkbcommon-dev \
  libxdg-basedir-dev librsvg2-dev libwayland-dev wayland-protocols libwlroots-0.18-dev libxcb1-dev \
  xwayland liblayershellqtinterface-dev qt6-base-dev qt6-wayland-dev qt6-base-private-dev python3 \
  desktop-file-utils"

IMAGE[ubuntu]=docker.io/library/ubuntu:26.04
INSTALL[ubuntu]="${INSTALL[debian]/libwlroots-0.18-dev/libwlroots-0.19-dev}"

IMAGE[fedora]=registry.fedoraproject.org/fedora:latest
INSTALL[fedora]="dnf install -y gcc gcc-c++ cmake git pkgconf bison flex ncurses-devel cairo-devel libinput-devel \
  libxkbcommon-devel libxdg-basedir-devel librsvg2-devel wayland-devel wayland-protocols-devel \
  wlroots-devel libxcb-devel xorg-x11-server-Xwayland-devel layer-shell-qt-devel qt6-qtbase-devel \
  qt6-qtbase-private-devel qt6-qtwayland-devel python3 desktop-file-utils"

IMAGE[opensuse]=registry.opensuse.org/opensuse/tumbleweed:latest
INSTALL[opensuse]="zypper --non-interactive install gcc gcc-c++ cmake git pkgconf bison flex ncurses-devel cairo-devel \
  libinput-devel libxkbcommon-devel libxdg-basedir-devel librsvg-devel wayland-devel \
  wayland-protocols-devel wlroots-devel libxcb-devel xwayland-devel layer-shell-qt6-devel \
  qt6-base-devel qt6-base-private-devel qt6-wayland-devel python3 desktop-file-utils"

# Run inside the container, on a copy of the source in /build/src.
BUILD='set -e
cp -a /src /build/src
cmake -S /build/src -B /build/b -Dconfig_OPTIM=ON -Dconfig_SOURCE_FALLBACK=OFF -Wno-dev
cmake --build /build/b -j"$(nproc)"
ctest --test-dir /build/b --output-on-failure
cmake -S /build/src/session/panel -B /build/p -Wno-dev
cmake --build /build/p -j"$(nproc)"
python3 -m py_compile /build/src/session/wmaker-next-settings
sh -n /build/src/session/wmaker-next-session
sh -n /build/src/session/wmaker-next-autostart'

refresh=false
distros=()
for a in "$@"; do
    case "$a" in
        --refresh) refresh=true ;;
        -h|--help) sed -n '2,12p' "$0"; exit 0 ;;
        *) [ -n "${IMAGE[$a]:-}" ] || { echo "Unknown: $a (${!IMAGE[*]})" >&2; exit 2; }
           distros+=("$a") ;;
    esac
done
[ ${#distros[@]} -gt 0 ] || distros=(arch debian ubuntu fedora opensuse)

# The commit's tree plus the submodules the build needs.
SRC="$(mktemp -d)"
trap 'rm -rf "$SRC"' EXIT
git -C "$REPO" archive HEAD | tar -x -C "$SRC"
for sm in submodules/libbase submodules/inih; do
    git -C "$REPO/$sm" archive HEAD | tar -x -C "$SRC/$sm"
done
mkdir -p "$LOGS"
echo "WMaker-Next $(git -C "$REPO" describe --tags --always) -> logs in $LOGS"

declare -A RESULT
for d in "${distros[@]}"; do
    img="localhost/wmaker-next-check-$d"
    log="$LOGS/$d.log"
    : > "$log"
    if $refresh || ! podman image exists "$img"; then
        printf '%-9s installing build packages...\n' "$d"
        podman rm -f "wmaker-next-check-$d" >/dev/null 2>&1
        if ! podman run --name "wmaker-next-check-$d" "${IMAGE[$d]}" sh -c "${INSTALL[$d]}" \
                >> "$log" 2>&1 ||
           ! podman commit -q "wmaker-next-check-$d" "$img" >> "$log" 2>&1; then
            podman rm -f "wmaker-next-check-$d" >/dev/null 2>&1
            RESULT[$d]="FAILED (packages, see $log)"
            continue
        fi
        podman rm -f "wmaker-next-check-$d" >/dev/null 2>&1
    fi
    printf '%-9s building and testing...\n' "$d"
    if podman run --rm -v "$SRC:/src:ro,Z" --tmpfs /build:exec "$img" sh -c "$BUILD" \
            >> "$log" 2>&1; then
        RESULT[$d]="ok"
    else
        RESULT[$d]="FAILED (build, see $log)"
    fi
done

echo
status=0
for d in "${distros[@]}"; do
    printf '%-9s %s\n' "$d" "${RESULT[$d]}"
    [ "${RESULT[$d]}" = ok ] || status=1
done
exit $status
