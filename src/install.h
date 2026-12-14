#pragma once

// `whereintheworld --install` and `--uninstall`: the binary puts itself in
// ~/.local/bin and registers its launcher entry and icon, all from files built
// into it, so a release is one file to download.
namespace Install {
int install();
int uninstall();
}
