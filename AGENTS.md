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

## The launcher icon

The desktop entry names the icon (`Icon=whereintheworld`), never a path. Omarchy draws it in the theme's colors from a template: `pkgbuild/whereintheworld.svg.tpl` (papercraft) and `pkgbuild/whereintheworld-arcade.svg.tpl` (arcade, a 16 by 16 pixel grid), which `bin/install` copies into `~/.config/omarchy/icons/<set>/whereintheworld.svg.tpl` before running `omarchy-theme-set-icons`. Colors are only the icon roles (`{{ icon_main }}`, `{{ icon_main_end }}`, `{{ icon_paper }}`, `{{ icon_shadow }}`, ...). `pkgbuild/whereintheworld.svg` is the same drawing in Tokyo Night colors, the fixed fallback the package installs to `/usr/share/icons`. Nothing may put a real file at `~/.local/share/icons/hicolor/scalable/apps/whereintheworld.svg`: Omarchy keeps it as the user's own and stops recoloring.

## Building and checking

```sh
git submodule update --init   # once
bin/build                     # build/whereintheworld
bin/test                      # Qt Test suite, offscreen
```

Run the app against a scratch data directory when trying things (`XDG_DATA_HOME`, `XDG_CONFIG_HOME`), never the real one. Updating the kit is a deliberate step: bump the submodule, rebuild, and look at every screen.
