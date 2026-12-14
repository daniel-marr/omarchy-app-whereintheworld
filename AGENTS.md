# Where in the World: working in this repo

A native Omarchy app (C++20, Qt 6 Quick, qmake). `SPEC.md` is the design; `README.md` is the user-facing summary.

## The interface is Omarchy UI

All Omarchy apps follow [Omarchy UI](https://github.com/omacom/omarchy-ui) so they look and behave the same. It is vendored here as a pinned submodule in `third_party/omarchy-ui` and compiled into the binary (`include(third_party/omarchy-ui/qt/omarchy-ui.pri)` in `whereintheworld.pro`, `OmarchyUi::registerTypes()` in `main.cpp`, `QQuickStyle::setStyle("Basic")`). Its own guidance is `third_party/omarchy-ui/AGENTS.md`, `docs/using-qt.md`, `spec/components.md` and `spec/tokens.md`.

Rules for any view you write or change:

- **Use the kit's component before writing one.** `O.Button`, `O.IconButton`, `O.ButtonGroup`, `O.Tabs`, `O.Card`, `O.Pane`, `O.Heading`, `O.SectionHeader`, `O.Separator`, `O.SettingRow`, `O.Toggle`, `O.Checkbox`, `O.RadioGroup`, `O.TextField`, `O.Menu`, `O.ListRow`, `O.Table`, `O.ShortcutSheet`, `O.Keycap`, `O.Badge`, `O.Banner`, `O.ProgressBar`, `O.ScrollArea`, `O.ConfirmDialog` and the rest of `spec/components.md`. Add an app type only where the kit has none, and build it from kit tokens.
- **Tokens, never literals.** Colours are `Theme.Color.*` (`foreground`, `background`, `accent`, `urgent`, `textDim`, `textFaint`, `track`, `scrim`, `popups.*`), structure is `Theme.Style.*` (`cornerRadius`, `spacing.*`, `font.*`, `space(px)`), borders are `Theme.Border.*`. No hard-coded colour, size, radius, font or duration the kit covers.
- **Qualify the imports** (`import Omarchy.Theme as Theme`, `import Omarchy.Ui as O`) so `O.Button` can never resolve to a Qt Quick Controls button.
- **Accent marks what is chosen**, not a fill: a selected button is `bordered: true; selected: true`. Urgent marks destructive actions.
- **Icons are Nerd Font glyphs** (`iconText: "\u{F0415}"`), as the kit draws them. No icon files or SVG paths.
- **Hand-drawn parts follow the theme through the kit's hook**: repaint a `Canvas` from `Theme.Tokens.onChanged` and `Theme.Color.onFadingChanged`.
- Look at a view under a dark and a light theme and under rounding 0 and 8 before calling it done: `OMARCHY_UI_THEME_DIR=third_party/omarchy-ui/fixtures/themes/catppuccin-latte OMARCHY_UI_ROUNDING=8 build/whereintheworld`.

## What stays the app's own

The map and globe (`mapitem.cpp`), the quiz engine, the data, the players, translations (`translator.cpp`, which follows the Omarchy language for the app's own strings), and `src/qml/MapPalette.qml`: the land fills, ocean, graticule and right/wrong colours the kit has no token for. Small helpers built from kit tokens: `AppText`, `FlagImage`, `FittedTitle`, `PlayerBadge`, `TrendChart`, `HintBar`, `RegionBar`, `ZoomControls`.

## Installing, the launcher entry and the icon

The release is one binary. `whereintheworld --install` (`src/install.cpp`) copies it to `~/.local/bin`, writes the launcher entry to `~/.local/share/applications` with `Exec=` the full path, and sets up the icon, all from files in `share/` built into the binary through `src/install.qrc`. `--uninstall` takes exactly those away and never touches the players' data. `install.sh` is the one-line install: Qt from pacman if missing, the latest release binary checked against its `.sha256`, then `--install`. `bin/install` builds and runs `--install` from a checkout. There is no Arch package.

The desktop entry names the icon (`Icon=whereintheworld`), never a path. Under Omarchy, `--install` puts the templates `share/whereintheworld.svg.tpl` (papercraft) and `share/whereintheworld-arcade.svg.tpl` (arcade, a 16 by 16 pixel grid) in `~/.config/omarchy/icons/<set>/whereintheworld.svg.tpl`, the fixed `share/whereintheworld.svg` at `~/.local/share/icons/whereintheworld.svg` (launchers only fall back to it), and runs `omarchy-theme-set-icons`, which draws the icon and links it at `~/.local/share/icons/hicolor/scalable/apps/whereintheworld.svg`. Templates use only the icon roles (`{{ icon_main }}`, `{{ icon_main_end }}`, `{{ icon_paper }}`, `{{ icon_shadow }}`, ...). Nothing may leave a real file at that hicolor path: Omarchy keeps it as the user's own and stops recolouring. Without Omarchy the fixed icon goes in hicolor instead.

Releases: bump `VERSION`, add the `CHANGELOG.md` section, push the tag `v<VERSION>`; `.github/workflows/release.yml` builds, tests and publishes.

## Building and checking

```sh
git submodule update --init   # once
bin/build                     # build/whereintheworld
bin/test                      # Qt Test suite, offscreen
```

Run the app against a scratch data directory when trying things (`XDG_DATA_HOME`, `XDG_CONFIG_HOME`), never the real one. Updating the kit is a deliberate step: bump the submodule, rebuild, and look at every screen.
