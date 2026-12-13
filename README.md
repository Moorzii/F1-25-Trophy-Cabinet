# Trophy Cabinet

A Swofty Launcher addon for F1 25 (Steam). Earn 25 trophies for real feats in Grand Prix, Instant Race, Driver Career and My Team. New trophies are announced by the game's own race notification and popup, and your collection lives on a **TROPHY CABINET** tile on the main menu.

Offline single player only. Trophy Cabinet only reads the race: it never changes gameplay, your saves or your settings.

## The trophies

| Trophy | How to earn it |
|---|---|
| MAIDEN WIN | Win a race. |
| DOUBLE DIGITS | Win 10 races. |
| HAT-TRICK | Win three races in a row. |
| FROM THE BACK | Win from P15 or lower on the grid. |
| PHOENIX | Win after being P10 or lower at the end of a lap. |
| RAIN MASTER | Win a wet race. |
| GRAND SLAM | Start from P1, win, set the fastest lap and lead every lap. |
| LIGHTS TO FLAG | Win and lead every lap. |
| CLEAN SHEET | Finish a race with no warnings or penalties. |
| PURPLE PATCH | Set the fastest lap in 10 races. |
| MONACO CROWN | Win at Monaco. |
| GLOBETROTTER | Win at 10 different circuits. |
| GRAND TOUR | Win at 24 different circuits. |
| TIME TRAVELLER | Win in five different seasons. |
| CENTURION | Finish 100 races. |
| PODIUM COLLECTOR | Finish on the podium 25 times. |
| IRON MAN | Finish 10 races in a row. |
| LEADER OF THE PACK | Lead 100 laps. |
| CHARGE | Finish 10 or more places higher than you started. |
| TEAMMATE DESTROYER | Finish ahead of your teammate in 10 races. |
| JOURNEYMAN | Win with five different teams. |
| WORLD CHAMPION | Win a drivers' title in a career. |
| GIANT KILLER | Win a drivers' title with a team that started the season in the bottom three. |
| CONSTRUCTORS' CHAMPION | Win the constructors' title in My Team. |
| HALL OF FAME | Unlock every other trophy. |

## What counts

- Race sessions (sprints included) in Grand Prix, Instant Race, Driver Career and My Team.
- Not Time Trial, split screen, co-op careers, multiplayer rooms or online sessions.
- Races of at least 25% distance by default (you can choose **Any length** in the settings).
- A restarted race or one you quit doesn't count. A race you retire from counts as a finish you didn't make.
- Wet race: you ran intermediates or wets, or the track was wet, for at least half of your laps.
- Career titles need you to have raced at least half of that season's rounds with Trophy Cabinet installed.
- Works with any seasons and tracks the game has loaded: circuits, teams and seasons are read from the game.
- Time Traveller counts career seasons, and Grand Prix seasons from season addons. The game's own Grand Prix season shares its year with the stock career, so it isn't counted on its own.

## Settings (ADDON SETTINGS)

- **Notifications**: the race notification and the results popup. Off still records everything.
- **Minimum race length**: 25% or longer (default), or Any length.
- **Detailed log**: writes every trophy's verdict after each race to the Swofty log, for bug reports.

## Your data

Everything is kept in plain text in Trophy Cabinet's addon storage (`races.csv`, `laps_led.csv`, `trophies.csv`, `careers/`). The launcher keeps it through updates and when you switch profiles.

## For testers

Two switch files in `<Swofty data folder>\addon-storage\moorzii.trophy-cabinet\` help testing. Races played with either one are marked as tests and never reach your real cabinet:

- `dev_preview.txt`: the screen shows every trophy unlocked.
- `dev_any_length.txt`: 1-lap races count (as tests).

## Changelog

### 1.0.0

- First release: 25 trophies, the race notification and results popup, and the TROPHY CABINET screen on the main menu.
