#!/bin/bash
# Where in the World: one-line install and update.
#
#   curl -fsSL https://raw.githubusercontent.com/daniel-marr/omarchy-app-whereintheworld/main/install.sh | bash
#
# Installs the Qt libraries it needs (with pacman, on Arch and Omarchy),
# downloads the release binary, checks its checksum, and runs its --install,
# which puts it in ~/.local/bin and adds it to the app launcher with its icon.
# Run it again to update. WHEREINTHEWORLD_VERSION=v0.1.0-alpha.1 installs that
# release instead of the latest.
set -euo pipefail

REPO="daniel-marr/omarchy-app-whereintheworld"
ASSET="whereintheworld-x86_64"
DEPS=(qt6-base qt6-declarative qt6-svg qt6-wayland)

fail() { echo "whereintheworld: $*" >&2; exit 1; }

[[ $(uname -m) == x86_64 ]] || fail "releases are built for x86_64 only; build from source instead (see the README)."
[[ $EUID -ne 0 ]] || fail "run this as your own user, not root: it installs into your home folder."
for tool in curl sha256sum; do command -v "$tool" >/dev/null || fail "needs $tool."; done

if command -v pacman >/dev/null; then
  missing=()
  for dep in "${DEPS[@]}"; do pacman -Q "$dep" >/dev/null 2>&1 || missing+=("$dep"); done
  if (( ${#missing[@]} )); then
    echo "Installing ${missing[*]}"
    sudo pacman -S --needed --noconfirm "${missing[@]}"
  fi
else
  echo "Not an Arch system: make sure Qt 6.8 or newer is installed (Qt Base, Declarative, SVG and Wayland)."
fi

if [[ -n ${WHEREINTHEWORLD_VERSION:-} ]]; then
  base="https://github.com/$REPO/releases/download/$WHEREINTHEWORLD_VERSION"
else
  base="https://github.com/$REPO/releases/latest/download"
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
echo "Downloading ${WHEREINTHEWORLD_VERSION:-the latest release}"
curl -fsSL "$base/$ASSET" -o "$tmp/$ASSET" || fail "couldn't download $base/$ASSET"
curl -fsSL "$base/$ASSET.sha256" -o "$tmp/$ASSET.sha256" || fail "couldn't download the checksum"
(cd "$tmp" && sha256sum --quiet -c "$ASSET.sha256") || fail "the download doesn't match its checksum; nothing was installed."

chmod +x "$tmp/$ASSET"
"$tmp/$ASSET" --install
