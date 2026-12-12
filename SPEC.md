# Where in the World: spec

A native Omarchy geography trainer: explore the world on a flat map or a
globe, then test yourself on countries, capitals, flags, and oceans and seas.
Rebuilt from the ground up from the browser app in
`aios/Personal/projects/world-of-where`.

| | |
|---|---|
| Name | `whereintheworld` (binary, package, `.desktop`, icon, Wayland app id). Shown as "Where in the World". |
| Audience | Ages 10 and up, and adults. One UI, no young-kids mode. Runs on Omarchy and Omarchy Kids. |
| Stack | C++20 and Qt 6 Quick, built with `qmake6` and `make` into one binary, installed as an Arch package. |
| Network | None. Everything, flags included, ships inside the binary. |
| UI design | https://claude.ai/artifact/8pXwUfsYbx2DMWYKtVrqJs (six screens) |
| Repo | This one. |
| OmaEdu draft | https://claude.ai/artifact/RoXjMjW3EaVMi2m7N5pDUS |
| Status | Phase 1 built (version 0.1.0). Section 13 records where the build differs from the draft. |

## 1. Review of the current app

About 2,600 lines of React 19, TypeScript and d3-geo, with a 140-line Express
server holding quiz history in SQLite. It runs as a user service on port 4173.

**Worth keeping (port the behaviour, not the code)**

- The quiz rules in `useQuiz.ts`: shuffled pool, a wrong click is a retry
  and never a skip, score counts first-try answers only, Soft reveals the
  target after two misses, Sticky keeps found countries marked.
- Generated hints (`hints.ts`): region, neighbours, population, and the
  capital in Flags mode. Never the answer itself.
- Map framing: Equal Earth for the world, a Mercator fit per continent,
  Oceania rotated to 170°E so the Pacific islands are not cut by the seam,
  the rest of the world dimmed but still drawn.
- The hard-won geometry fixes: backwards-wound island rings, label and hit
  targets placed on a country's largest landmass, an enlarged click target
  for countries too small to hit.
- Oceans and seas as their own mode (5 oceans, 22 seas, Pacific and Atlantic
  each quizzed as one body).

**What the rebuild fixes**

| Today | Rebuild |
|---|---|
| A web page plus a Node server and a systemd unit | One native binary, no server, no port |
| Flags hotlinked from flagcdn.com | Flags bundled, works offline |
| No players: a name typed after each run | Pick a player once, history follows them |
| Light theme only, hard-coded palette | Follows the Omarchy theme live, light and dark |
| SVG with about 250 DOM paths, re-projected through React | GPU scene graph, 60 fps pan, zoom and spin |
| Flat map only | Flat map and globe, same data, same quizzes |
| Mouse only | Keyboard first, mouse for the map |
| Countries and water are two parallel code paths | One quiz engine over a generic "place" |
| English only | Every string translatable, follows the Omarchy language |

**Data problems carried by the current datasets, to fix in the data build**

- Russia sits only under Europe. Give places a list of regions so Russia is
  in both Europe and Asia pools.
- Taiwan and Kosovo have no population figure. Replace the stale
  `country-json` population list with one current source for all countries.
- Christmas Island and the Cocos Islands have no shape. Territories without
  a capital are drawn but never quizzed; keep that rule.

## 2. Scope

**Phase 1 (this spec)**

- Explore: flat map and globe, region filter, country card, search.
- Quiz: countries, capitals, flags, currencies, oceans and seas. Soft and
  Hard. Sticky. Playable on the map or the globe.
- Sounds, with a one-key, one-click toggle.
- Players: a name and a score history, stored locally.
- Results, history with trend, "practise the ones you missed".
- Settings, live Omarchy theme, language, keyboard shortcuts, packaging.

**Phase 2**

- Typed-answer quiz, US states.

**Phase 3**

- OmaEdu: profiles, experience points and mastery move to the hub. Local
  players are deleted (section 7).

**Not planned**: multiplayer, online leaderboards, map tiles or satellite
imagery, a realistic 3D earth.

## 3. Screens

Screen numbers match the artboards on the design canvas.

1. **Explore, flat map.** Full-bleed map. Top bar: Explore, Quiz and History
   tabs, search, Map or Globe switch, current player, settings. A row of
   region chips. Clicking a country opens its card (flag, capital,
   population, area, currency, borders) with "Quiz this region".
2. **Explore, globe.** The same screen with the globe. Drag or arrow keys
   spin it, picking a region or a search result turns the globe to it.
   Switching Map and Globe morphs one into the other rather than cutting.
3. **New quiz.** One sheet: who is playing, where, find by, Soft or Hard,
   keep found countries marked, play on map or globe. Enter starts.
4. **Quiz in progress.** Chrome drops away. A thin progress line across the
   top, one panel with the prompt, feedback, hint and three counters (found,
   first try, streak). The active region is drawn in its plain map colours,
   a found country turns green, a wrong click turns red. No icons on the map.
5. **Results and history.** The score, time, best streak, hints used, the
   list of places missed with a one-key "practise these", and that player's
   trend for the same quiz.
6. **Settings.** Players, quiz and map defaults. Appearance has nothing to
   set: it shows that the app follows Omarchy. A placeholder for OmaEdu.

Also needed, not drawn: History tab (all runs for a player, filterable),
shortcut overlay, search results list, confirm dialogs.

### Layout rules

- Hyprland tiles windows, so the app must work at half and quarter screen.
  Minimum 720 by 480. Below 900 wide the country card becomes a bottom
  sheet and the region chips become a dropdown.
- Inserted or opened things appear by the pointer when it is over the map.
- Every panel, button and dialog uses the Hyprland rounding (`theme.radius`,
  6 on the development machine, 0 on stock Omarchy). Small elements cap at 4.
- The sound toggle is always one click away: a speaker button in the top bar
  and in the quiz bar, and `M` from anywhere.

### Keyboard

| Key | Action |
|---|---|
| `Space` | Main action: start a quiz, practise missed, next |
| `G` | Switch map and globe |
| `1` to `8` | Region (World, Africa, Asia, Europe, N. America, S. America, Oceania, Oceans and seas) |
| `/` | Search for a country, capital or sea |
| `L` | Country names on or off (Explore only) |
| `H` | Hint (Soft quizzes) |
| `M` | Sound on or off |
| `+` `-` `0` | Zoom in, zoom out, reset the view |
| Arrows | Pan the map or spin the globe |
| `N` | Turn the globe north up |
| `Tab` | Next tab: Explore, Quiz, History |
| `R` | Play the same quiz again (results screen) |
| `Esc` | Close the sheet, or quit the quiz (asks first, the run is unsaved) |
| `?` | Show every shortcut |
| `Q` | Quit (asks first during a quiz) |

Answering stays a mouse click on the map: that is the skill being trained.

## 4. Omarchy compatibility

**Theme.** `Theme` reads `~/.local/state/omarchy/current/theme/colors.toml`
and re-arms its watcher on every change, because a theme switch replaces
files and symlinks. It never writes to Omarchy's config. Unlike the simpler
Omarchy apps it reads the whole palette, not only `accent`:

| Token | From `colors.toml` | Fallback |
|---|---|---|
| Window | `background` | `#101315` |
| Panels | `lighter_background`, else background mixed 6% toward foreground | |
| Ocean | `dark_background` | |
| Text | `foreground`; secondary text is foreground mixed 25% toward background | `#cacccc` |
| Accent | `accent` | `#FFD60A` |
| Light or dark | `mode` | dark |
| Map hues | `blue green yellow magenta cyan red` | |

- **Light themes are supported.** `mode = "light"` switches the Material
  style to light. The skill's default of always-dark is not enough here.
- **Map colours are derived, not fixed.** Each country gets one of six fills:
  a theme hue mixed about 42% toward the background (50% on light themes).
  A greedy colouring over shared borders keeps neighbours apart, computed at
  data-build time.
- **Right is green, wrong is red, as plain fills.** No ticks, crosses or
  other marks on the map. The theme's own `green` and `red` are used when
  they really are green and red. Some themes are not: Solitude, the theme on
  the development machine, defines both as grey. When a theme's `green` or
  `red` falls outside its hue range, or the two are too close to tell apart,
  the app uses a fixed green and red tuned to the theme's light or dark mode,
  so the answer colours are always readable.
- **Monochrome themes.** When the six map hues are closer than a threshold
  (Solitude again) the map uses six lightness steps of the foreground. The
  design canvas shows this.
- Text contrast is checked at load: if secondary text falls under 4.5:1
  against its panel it is pulled toward the foreground until it passes.

**Fonts.** The app inherits Omarchy's font and does not bundle or pick one.

- Family: the system font Omarchy sets (what `omarchy-font-current` reports,
  JetBrainsMono Nerd Font on the development machine), resolved through
  fontconfig and re-read when it changes.
- Size: the `[font]` section of the theme's `shell.toml`. `base-size` is the
  root of the scale, and the same ratios as the Omarchy shell derive caption,
  body, subtitle and heading. Per-token overrides in that file are honoured.
- No font size is hard-coded in QML. Everything reads `theme.font.<token>`.

**Corner radius.** Omarchy has one radius: Hyprland's `decoration:rounding`,
which themes and users set. `Theme` asks `hyprctl` for the effective value,
polls for changes, and exposes it as `theme.radius`. Panels, dialogs,
buttons, chips, the country card, flag thumbnails and map label backgrounds
all use it. Small elements cap at `min(4, radius)`. Only true circles
(player badges) keep a fixed radius. Border widths and control fill alphas
come from `[controls]` in `shell.toml`.

**Language.** Every visible string is `qsTr()` or `tr()` with `%1`
placeholders and `%n` plurals. The `Translator` from the Omarchy app template
follows `~/.config/omarchy/language` live, sets the default `QLocale` and the
layout direction. Numbers and dates go through `Qt.locale()`. Phase 1 ships
English. Country, capital and sea names are data, keyed by place id in
`src/i18n/places.<code>.json`, so a language can be added without touching
code.

**The rest.** `app.setDesktopFileName("whereintheworld")`, `QGuiApplication`,
no `QFileDialog` (the app opens no files), a missing or unreadable database is
reported in the window, saves are atomic.

## 5. Architecture

C++ owns state and anything that can fail. QML owns layout and keys.

```text
whereintheworld.pro
bin/build  bin/test  bin/install  bin/build-data
src/main.cpp
src/theme.{h,cpp}           full palette, radius, light or dark
src/translator.{h,cpp}      Omarchy language, live
src/geodata.{h,cpp}         places, geometry, lookups, hit testing
src/projection.{h,cpp}      flat and globe projections and their inverse
src/mapitem.{h,cpp}         the map: a QQuickItem on the scene graph
src/quizsession.{h,cpp}     one quiz run, no UI knowledge
src/hints.{h,cpp}           generated hint text
src/store.{h,cpp}           SQLite: runs, settings
src/players.h               PlayerProvider and ProgressSink interfaces
src/localplayers.{h,cpp}    the only local-accounts code (deleted in phase 3)
src/Main.qml  ExploreScreen.qml  QuizScreen.qml  QuizSetupSheet.qml
src/ResultsScreen.qml  HistoryScreen.qml  SettingsScreen.qml
src/CountryCard.qml  PlayerPicker.qml  ShortcutOverlay.qml  KeyCap.qml
src/data/                   built by bin/build-data, compiled into the binary
src/flags/                  SVG flags
src/i18n/
tests/whereintheworld_tests.{pro,cpp}
pkgbuild/PKGBUILD  pkgbuild/whereintheworld.desktop  pkgbuild/whereintheworld.svg
```

Runtime dependencies: `qt6-base` (includes the SQLite driver),
`qt6-declarative`, `qt6-svg`, `qt6-wayland`. All are on a stock Omarchy
install. No WebEngine, no Qt Quick 3D, no Qt Location, no Qt Multimedia.

**Sounds.** Four short effects (right, wrong, run finished, personal best),
synthesised by the data build and compiled in. They play through PipeWire's
`pw-play`, or `paplay`, so the app needs no `qt6-multimedia`. On by default,
remembered per machine. If neither player is installed the speaker button is
disabled and its tooltip says why.

### The map

One `MapItem` draws both the flat map and the globe. The projection is a
property, so switching is an animation and not a second widget.

- **Geometry is prepared at build time** by `bin/build-data`: polygons from
  Natural Earth are cleaned (ring winding), cut at the two seams the app uses
  (180° and, for the Pacific view, 10°W), triangulated in longitude and
  latitude by clipping every polygon to a 2° grid (so no triangle is large
  enough to bend wrongly on the globe, and the seams are always cell edges),
  and written to a compact binary file. One level of detail, 1:50m, with the
  two countries it leaves out (Tuvalu, Gibraltar) taken from 1:10m.
- **Each frame only re-projects vertices.** The triangle index buffer never
  changes. Projecting on the order of 100,000 vertices on the CPU is well
  under a frame, and the result goes into one `QSGGeometryNode` per fill
  colour using Qt's built-in vertex-colour material, so no custom shaders and
  no shader build tools are needed.
- **Globe.** Orthographic projection. Vertices on the far side are clamped
  to the limb, which collapses hidden triangles onto the rim. A rim stroke
  and the graticule are drawn on top.
- **Morph.** Map to globe interpolates each vertex between its two projected
  positions over about 400 ms.
- **Hit testing** is on the CPU: un-project the pointer to longitude and
  latitude, test bounding boxes, then point-in-polygon. If nothing is hit,
  the nearest small country within 12 px wins, which replaces the current
  invisible hit circles.
- **Labels** are placed on the largest landmass and culled when they
  collide, larger countries first.

**Milestone 0 result.** About 195,000 fill vertices and 105,000 border
vertices. Spinning the globe takes 7 to 8 ms a frame on an Intel HD 630 (4 to
5 ms of it in `updatePaintNode`), inside the 16 ms of a 60 fps frame, so the
CPU projection stays and the shader fallback was not needed. A second, coarse
level of detail turned out to be unnecessary too.

### The quiz engine

`QuizSession` is a `QObject` that knows nothing about maps. It is given a
list of place ids and a config, and exposes the prompt, feedback, counters
and `submit(placeId)`.

- A **place** is anything with an id, a name, a shape and regions:
  `country:SVN`, `water:pacific`. Countries and water share one code path.
- A **prompt kind** turns a place into a question: name, capital, flag or
  currency. Adding a quiz type is adding a prompt kind.
- A session can be started from a config alone (`whereintheworld quiz
  --region europe --prompt country-name --hard`), so a hub can launch a
  specific check later.
- Elapsed time counts focused time only: the clock stops when the window
  loses focus or nothing has happened for 30 seconds.
- Rules are the current ones, plus streak, elapsed time, hints used, and a
  per-place record of wrong attempts.
- "Practise these" starts a session over the places missed in the last run.
  Practice runs are saved but flagged, and excluded from the trend.

### Storage

SQLite at `~/.local/share/whereintheworld/whereintheworld.db`, opened through
Qt SQL. Settings in `~/.config/whereintheworld/config.ini`.

```sql
runs      (id, player_id, started_at, duration_ms, region, prompt_kind,
           difficulty, sticky, view, practice, score, total, hints_used,
           best_streak)
run_items (run_id, place_id, wrong_attempts, hinted, ms_to_answer)
players   (id, name, colour, created_at)        -- local accounts only
```

`run_items` is new. It costs nothing now and is exactly what mastery needs
later: which places a learner knows, per prompt kind, over time.

The existing database is empty, so there is nothing to migrate.

## 6. Players (phase 1)

Deliberately basic, as asked: a name and a score history.

- First launch asks for a name. The player chip in the top bar switches
  player; the quiz sheet shows who is playing.
- No passwords or PINs. This is a family computer convenience, not security.
- Settings can rename a player, or remove one with their history after a
  confirmation that names what will be deleted.
- A player has an id, a name and a colour for the initial badge. Nothing else.

## 7. OmaEdu alignment and deleting local players

Based on the October 2026 draft linked at the top. That draft is not a spec,
so everything here is anticipation, built so that being wrong is cheap.

### What the draft implies for this app

| OmaEdu draft | What this app does about it now |
|---|---|
| The hub holds profiles. Apps never ask a parent for anything. | Players sit behind an interface and are deleted in phase 3 (below). No PINs, no parental settings here. |
| Apps emit learning events: started, attempted, struggled, mastered. | `QuizSession` emits exactly these four internally from day one, into the local `run_items` log. |
| XP is 1 per minute of focused learning, only when mastery is verified. The hub aggregates it. | The app records focused time and never shows or computes XP itself. |
| Mastery is 90%+ on a rigorous check, with spaced rechecks. | A Hard run is the rigorous check: no hints, no reveal, first-try accuracy. Soft runs are practice. Quizzes can be launched from a config, so the hub can schedule a recheck. |
| Apps declare the skills they teach in a manifest, tagged to a skill graph. | A draft `manifest.json` ships in the repo. One skill per region and prompt kind, for example `geo.locate.country-name.europe`. Ids live in one table so they can be swapped for skill-graph (CASE) ids. |
| The guide can ask an app to explain, hint, make it easier or harder, suggest next. | Each maps to something the engine already has: hint text, the country card, Soft or a smaller region, Hard or the whole world, the weakest region from history. They are exposed as invokable actions, unused until the hub exists. |
| Colour comes from the family's Omarchy theme, delivered as tokens by the hub. | `Theme` is the single source of colour, font and radius. Swapping its input from Omarchy's files to hub tokens touches one class. Light themes already work, which the draft's Kids theme needs. |
| Layout, type, spacing and motion come from a shared design system. | All sizes, spacing and durations live in one QML `Style` singleton, so adopting the shared system is a token swap. |
| Apps are sandboxed with network off. | The app makes no network calls and reads and writes only its own data and config directories. |
| The hub signs the learning log. | Nothing to do: the app only emits events. |

### Two mismatches to raise in the OmaEdu spec

1. **No Qt or C++ binding.** The draft lists a Rust core with TypeScript and
   Godot bindings. This app is C++ and Qt, as are Omarchy's own apps. The hub
   protocol should be language-neutral (a local socket with JSON, or a C ABI
   on the Rust core) or native Omarchy apps cannot join.
2. **Audience.** The draft's design rules say big targets and playful motion.
   This app is specified for ages 10 and up with a dense, keyboard-first UI.
   The shared design system needs an older-learner density, or this app needs
   a second layout.

### Deleting local players

The app talks to two small interfaces and never to the local tables directly:

```cpp
class PlayerProvider {           // who is playing
    virtual QList<Player> players() const = 0;
    virtual Player current() const = 0;
    virtual void setCurrent(const QString &id) = 0;
};
class ProgressSink {             // where learning events go
    virtual void event(const LearningEvent &e) = 0;
    virtual void runFinished(const RunRecord &run) = 0;
};
```

Phase 1 implements both in `localplayers.{h,cpp}`. When the hub exists, an
`omaedu.{h,cpp}` implements the same two interfaces and local accounts are
removed by:

1. Deleting `src/localplayers.{h,cpp}` and `src/PlayerPicker.qml`.
2. Dropping the `players` table (a one-time import offers to attach each
   local player's runs to a hub profile first).
3. Removing the Players section from Settings.

Nothing else references local accounts. A test enforces that: the quiz,
store and screen code compile against the interfaces only.

### Event shape (proposal)

```json
{
  "app": "whereintheworld",
  "learner": "<hub profile id>",
  "at": "2026-12-06T10:42:00Z",
  "type": "attempted",
  "skill": "geo.locate.country-name.europe",
  "item": "country:SVN",
  "correct": false, "attempt": 1, "hinted": false,
  "focused_ms": 4200
}
```

`started` and `mastered` carry the run config, score, total and focused time
instead of an item. Field names are chosen to map onto Caliper assessment
events, which the draft names as the vocabulary; the exact profile is the
hub's to fix. Place ids are stable (ISO 3166-1 alpha-3 for countries).

## 8. Currency quiz

In phase 1. The country data carries currencies for 246 of 250 entries, and
the country card shows the currency.

The design problem is shared currencies. Among independent countries the euro
is used by 26, the US dollar by 10, the West African CFA franc by 8, and 11
more currencies by two or more. So "Currency" in the quiz sheet offers two
directions:

- **"Find a country that uses the Peruvian sol."** The prompt is a currency,
  the answer is a click on the map, like every other mode. Any country using
  it is correct. A shared currency is asked once per run, not once per
  country, so a Europe run asks for the euro once.
- **"Which currency does Peru use?"** The prompt is a highlighted country,
  the answer is one of four currency names, picked with `1` to `4` or a
  click. The three wrong options come from the same region, so they are
  plausible. This is the only mode with a multiple-choice panel.

Hints in currency mode give the region and neighbours, never the currency
name or the country name.

## 9. Data and licences

| Data | Source | Licence |
|---|---|---|
| Country shapes, marine areas | Natural Earth | Public domain |
| Names, capitals, regions, borders, area, currencies | `world-countries` (mledoze/countries) | ODbL 1.0, to confirm and credit in the README |
| Population | One current source for all countries, to choose in milestone 1 | To confirm |
| Flags | `flag-icons` SVG set | MIT, to confirm |

`bin/build-data` is a script run by the developer, not at package build
time. Its output is committed under `src/data/` so the package builds with no
network and no Node.

## 10. Testing

`bin/test` builds a Qt Test binary from `../src/*.cpp` and runs it offscreen.

- `QuizSession`: every rule in section 5, including retry-not-skip, the
  two-miss reveal, sticky, streaks, and practice runs.
- `Projection`: forward then inverse returns the same point, for each view.
- `GeoData`: hit tests for known points (a capital hits its country), small
  islands are reachable, every quizzable place has a shape and a name.
- `Theme`: full palette parsing, missing keys, light mode, the monochrome
  fallback (with Solitude's `colors.toml` as a fixture), live reload.
- `Store`: runs and items round-trip, removing a player removes their runs,
  the database lives in a temp directory.
- Interaction: an offscreen harness loads `qrc:/Main.qml`, plays a short
  quiz by clicking projected coordinates, and saves screenshots.

## 11. Milestones

| | Outcome |
|---|---|
| 0 | Renderer spike: flat map, globe and morph at 60 fps on fine geometry. Go or switch to the shader fallback. |
| 1 | Data build, Explore on map and globe, regions, country card, search, theme and rounding live. |
| 2 | Quiz engine with all five prompt kinds including currency, setup sheet, quiz screen, results. |
| 3 | Players, history, practise-missed, settings. |
| 4 | Sounds, shortcut overlay, language plumbing, narrow-window layout, tests, PKGBUILD, README with screenshot. |

Then the old service and its mDNS alias can be stopped and the browser app
retired. That is a separate step and needs a go-ahead.

## 12. Decisions and open questions

Decided in review: build in this repo; plain green and red answer colours;
currencies and sounds in phase 1; fonts and radius inherited with the palette.

Open:

1. **Kosovo and Taiwan.** Neither is a UN member and there is no
   international consensus on either. Built as recommended: both are drawn
   and quizzed, as most geography quizzes do, and their cards say "Not a UN
   member state". Awaiting a decision; changing it is one line in the data
   build.
2. **Population source.** Still the old app's country-json figures, which
   are dated and miss Taiwan and Kosovo. World Bank and UN figures are both
   usable.
3. **OmaEdu protocol.** The two mismatches in section 7.

## 13. As built

Where phase 1 differs from the draft above, and why.

- **Name.** The binary, package and app id are `whereintheworld`; the window
  title is "Where in the World". The repo folder keeps its name.
- **Quiz pool.** Quizzes ask about the 197 sovereign states (193 UN members,
  Vatican City, Palestine, Kosovo, Taiwan) plus French Guiana, 198 in all:
  Africa 54, Asia 49, Europe 46, North America 23, South America 13, Oceania
  14. French Guiana is part of France, but it fills its own stretch of the
  South American mainland, so a South America quiz without it leaves a gap;
  its card says "Overseas region of France". Other territories are drawn and
  explorable but never asked; the old app asked about Guernsey and Åland.
- **Map colours.** Country fills come from the theme's blue, yellow, magenta
  and cyan (and two mixes of them), never its green or red, so a found country
  and a wrong click always stand out. Hues that lean green or red, like
  Gruvbox's aqua "cyan", are pulled toward blue.
- **Type scale.** App sizes are the shell's `[font]` tokens times 7/6, so body
  text is 14 px at Omarchy's default base size of 12 and grows with it.
- **Tiny places** (Vatican City, Maldives, Pacific islands) are drawn as dots
  when they are too small to see, and the dot is the click target. In a quiz
  every place being asked about gets one; exploring the whole world, none do.
- **Oceans and seas** keep only their outer rings (the Atlantic had a hole
  where the Sargasso Sea was) and have no outlines, so the split Pacific and
  Atlantic read as one ocean each.
- **Map styles.** Settings offers three, with live previews: Map (the
  default; a fixed atlas palette: light blue sea, soft
  yellow, orange, lavender, pink, sand and periwinkle countries, dark grey
  borders, no green or red fills), Satellite (NASA Blue Marble, July 2004,
  5400 × 2700, bundled, 2.2 MB) and Theme (every map colour from
  Omarchy). Fresh installs default to Map, Soft help, opening in Map, and
  keep-found, names and sounds all on. Satellite drapes the image over the 2° ocean
  sphere with Qt's built-in texture material, decodes it only while showing,
  and draws states as translucent tints: dimmed outside the region, green for
  found, red for wrong, accent for selected. Labels over imagery get an
  outline. The chrome of the window follows Omarchy in every style.
- **The world map** is a Miller projection (a rectangular wall map), not Equal
  Earth: it fills the view edge to edge, crops to 58°S–84°N by default, and
  scrolls sideways without end, turning the world in whole 2° steps so the seam
  always falls between the 2° cells the map is cut into. Switching to the globe
  folds the rectangle into the Equal Earth oval (the first 45% of the
  animation), then closes the oval into the globe; switching back reverses it.
  Oceans and seas and every continent use the same rectangle: a continent
  is the rectangle zoomed to it, so quizzes scroll endlessly too and can zoom
  out to the whole world.
- **Focus.** Pressing the map takes the keyboard back from a text field, and
  Esc leaves a text field before doing anything else.
- **The globe** turns with two angles, so north is always up; there is no
  separate "north up" key.
- **Tab** between Explore, Quiz and History is not bound, since Tab moves
  keyboard focus between controls.
- **Languages.** Every string is translatable and country names follow the
  Omarchy language in the 23 languages the country data covers. Only English
  UI text ships so far.
- **Testing.** `bin/test` runs 40 cases. The screenshot harness renders
  offscreen through OpenGL (`QT_QUICK_BACKEND=rhi QSG_RHI_BACKEND=opengl`);
  Qt's default offscreen software renderer can't draw the map's geometry.
