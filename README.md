# Where in the World

![A Europe quiz in the Map style: eighteen countries found in green, a wrong guess on Poland in red, and a hint in the panel](docs/quiz.png)

Learn the world's countries, capitals, flags, currencies, oceans and seas, on a
flat map or a spinning globe. A native Omarchy app: one window, driven from the
keyboard, following your Omarchy theme, font, corner rounding and language as
you change them.

- **Three map styles**, picked in Settings: **Map** (the default) draws classic
  atlas colours, **Satellite** uses NASA's Blue Marble imagery, and **Theme**
  takes your Omarchy theme's colours. The rest of the window always follows Omarchy.
- **Explore** any region, on the map or the globe. The world map fills the
  window edge to edge and scrolls sideways without end, so any country can sit
  in the middle; switching to the globe folds it through an oval into a sphere.
  Click a country for its
  flag, capital, population, area, currency and neighbours, or press `/` and
  type to find one.
- **Quiz** yourself by country name, capital, flag or currency, by continent or
  the whole world, or on the oceans and seas. Answer by clicking the map. A
  wrong click is a retry, never a skip; the score is what you got right first
  time.
- **Soft** gives hints when you ask and lights up the answer after two
  misses. **Hard** gives nothing, and a Hard run of 90% or more counts as
  mastery.
- **Practise** just the ones you missed with one key, and see each player's
  trend for every quiz.

Quizzes ask about the 197 countries most geography quizzes use: the 193 UN
members plus Vatican City, Palestine, Kosovo and Taiwan. French Guiana, an
overseas region of France on South America's mainland, is asked too. Other
territories such as Greenland and Puerto Rico are on the map and in Explore,
but never asked.

> **Alpha.** Where in the World is an early public release: everything below
> works, and rough edges are expected. Please
> [report anything odd](https://github.com/daniel-marr/omarchy-app-whereintheworld/issues),
> including wrong map data.

## Install

```sh
curl -fsSL https://raw.githubusercontent.com/daniel-marr/omarchy-app-whereintheworld/main/install.sh | bash
```

That installs the Qt libraries it needs if any are missing (with `pacman`, on
Omarchy and Arch), downloads the latest release, checks its checksum and
installs it for your user:

- the app in `~/.local/bin/whereintheworld`, one self-contained binary with
  the map, flags, sounds and translations built in;
- **Where in the World** in the app launcher (`Super + Space`);
- the launcher icon. On Omarchy it is drawn in your theme's colours and
  redrawn whenever you switch themes, in the Papercraft or Arcade icon set
  alike, the same way Omarchy's own apps' icons are. Elsewhere it is a fixed icon.

Run the same command again to update. To install a particular release, set
`WHEREINTHEWORLD_VERSION=v0.1.0-alpha.1` before `bash`. To remove it:

```sh
~/.local/bin/whereintheworld --uninstall
```

That keeps your players, scores and settings. Releases are built for x86_64
Linux with Qt 6.8 or newer; on other systems, build from source (below).
Sounds play through PipeWire's `pw-play` or `paplay`; if neither is there the
speaker button says so.

## Screenshots

Each one uses a different Omarchy theme. The map style is set in Settings; the
rest of the window always follows the theme.

| | |
|---|---|
| ![The world map in the Map style, with Japan's card open](docs/map.png) | ![The Satellite globe turned to South America, with Brazil selected](docs/globe.jpg) |
| **Explore, Map style.** The full-bleed world map with names and a country card. Tokyo Night. | **Explore, Satellite style.** NASA's Blue Marble on the globe. Tokyo Night. |
| ![Africa in the Theme style under Catppuccin Latte, with Kenya selected](docs/theme-latte.png) | ![A capitals quiz on the globe in the Theme style under Everforest](docs/capitals-globe.png) |
| **Explore, Theme style.** Africa in a light theme's own colours. Catppuccin Latte. | **Capitals quiz on the globe, Theme style.** Found in green, a wrong click in red. Everforest. |
| ![A currency quiz over South America in the Satellite style under Rose Pine](docs/currency-satellite.jpg) | ![A world flags quiz in the Theme style under Kanagawa](docs/flags.png) |
| **Currency quiz, Satellite style.** Pick from four. Rose Pine. | **Flags quiz across the world, Theme style.** Kanagawa. |
| ![Oceans and seas in the Theme style under Nord, with the Mediterranean selected](docs/seas.png) | ![The results screen after a Europe quiz](docs/results.png) |
| **Oceans and seas, Theme style.** Nord. | **Results.** First-try score, misses to practise, and the trend. Tokyo Night. |

![Settings, with the Map, Satellite and Theme styles](docs/settings.png)

## Command line

You can also open straight into a quiz:

```sh
whereintheworld --region europe --prompt capital --hard
whereintheworld --region water --globe
```

Regions: `world`, `africa`, `asia`, `europe`, `north-america`,
`south-america`, `oceania`, `water`. Prompts: `country`, `capital`, `flag`,
`currency-find`, `currency-pick`.

## Keyboard

| Key | Action |
|---|---|
| `Space` | Start a quiz; on the results, practise the ones you missed |
| `G` | Switch map and globe |
| `1` to `8` | Pick a region |
| `/` | Find a country, capital or sea |
| `L` | Country names on or off |
| `H` | Hint, on Soft |
| `1` to `4` | Pick a currency, in "Name the currency" |
| `M` | Sound on or off |
| `+` `-` `0` | Zoom in, zoom out, reset the view |
| Arrows | Pan the map or spin the globe |
| `R` | Play the same quiz again, on the results |
| `Esc` | Close, go back, or quit the quiz (asks first) |
| `?` | Show every shortcut |
| `Q` | Quit (asks first during a quiz) |

Scroll to zoom, drag to pan or spin, double-click to zoom in.

## Players and OmaEdu

Players are deliberately simple for now: a name and a score history, kept in
`~/.local/share/whereintheworld/whereintheworld.db`. Every run also records
each question's result and an OmaEdu-shaped learning log (started, attempted,
struggled, completed, mastered), so the OmaEdu hub can take over profiles,
experience points and mastery later.

Local players sit behind two interfaces in `src/players.h`. When OmaEdu
arrives, its implementation goes in `main.cpp` and the local accounts are
deleted: `src/localplayers.{h,cpp}`, `src/qml/PlayerPicker.qml` and the
Players section of Settings. A test makes sure nothing else depends on them.

## From source

You need a C++20 compiler, `make` and Qt 6.8 or newer (`qt6-base`,
`qt6-declarative`, `qt6-svg`, and `qt6-wayland` to run under Wayland).

```sh
git clone --recurse-submodules https://github.com/daniel-marr/omarchy-app-whereintheworld.git
cd omarchy-app-whereintheworld
bin/install      # builds, then installs for your user as the one-line install does
```

## Development

```sh
bin/build        # qmake6 and make into build/whereintheworld
bin/test         # builds and runs the Qt Test suite offscreen
bin/build-data   # regenerates the map, places, flags and sounds (needs Node)
```

- `src/` is the C++ and the QML: `mapitem.cpp` draws the flat map and the
  globe from one set of triangles on the Qt Quick scene graph, and morphs
  between them; `quizsession.cpp` runs a quiz and knows nothing about maps;
  the interface is [Omarchy UI](https://github.com/omacom/omarchy-ui),
  vendored in `third_party/omarchy-ui`, which follows Omarchy's theme, font,
  rounding and language; `src/qml/MapPalette.qml` adds only the map's own
  colours. See `AGENTS.md` for how views are written.
- `tools/build-data/build.mjs` turns the open datasets into
  `src/data/places.json` and `src/data/world.bin`. Its output is committed, so
  building the app needs no network and no Node.
- `share/` holds the launcher entry, the icon templates Omarchy draws in the
  theme's colours (`whereintheworld.svg.tpl`, and the pixel
  `whereintheworld-arcade.svg.tpl`) and the fixed icon. They are built into
  the binary, and `--install` writes them out.
- `SPEC.md` is the design spec.

## Releasing

1. Set the new version in `VERSION` and add its section to `CHANGELOG.md`.
2. Commit, then tag and push: `git tag v$(cat VERSION) && git push origin main --tags`.

The Release workflow builds and tests that tag, checks it matches `VERSION`,
and publishes `whereintheworld-x86_64` with its checksum, using the
changelog section as the release notes. The one-line install picks it up
straight away. Releases are published as normal releases rather than
pre-releases, because GitHub's "latest" (which the install uses) skips
pre-releases; the alpha is in the version number.

## Licence

MIT, see `LICENSE`. The map and country data have their own licences, listed
in `src/data/LICENSE.md`; the country facts are from mledoze/countries under
the ODbL.
