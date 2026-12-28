# Trophy Cabinet

A Swofty Launcher addon for F1 25 (Steam). Earn 40 trophies for real feats in Grand Prix, Instant Race, Driver Career and My Team, plus a trophy for every season you have installed. When the result is final, a **TROPHY UNLOCKED** card swipes in over the celebration, and your collection lives in a trophy cabinet styled like the game's own menus, opened from a **TROPHY CABINET** entry on the main menu.

Offline single player only. Trophy Cabinet only reads the race: it never changes gameplay, your saves or your settings.

## The trophies

| Trophy | Tier | How to earn it |
|---|---|---|
| MAIDEN WIN | Bronze | Win a race. |
| DOUBLE DIGITS | Silver | Win 10 races. |
| HALF CENTURY | Gold | Win 50 races. |
| HAT-TRICK | Silver | Win three races in a row. |
| FROM THE BACK | Silver | Win from P15 or lower on the grid. |
| PHOENIX | Bronze | Win after being P10 or lower at the end of a lap. |
| RAIN MASTER | Bronze | Win a wet race. |
| POLE SITTER | Bronze | Win from P1 on the grid 10 times. |
| UNSTOPPABLE | Gold | Win five races in a row. |
| STORM CHASER | Silver | Win five wet races. |
| GRAND SLAM | Gold | Start from P1, win, set the fastest lap and lead every lap. |
| LIGHTS TO FLAG | Silver | Win and lead every lap. |
| CLEAN SHEET | Silver | Finish a race with no warnings or penalties. |
| PURPLE PATCH | Bronze | Set the fastest lap in 10 races. |
| CLEAN STREAK | Silver | Finish five races in a row with no warnings or penalties. |
| MONACO CROWN | Bronze | Win at Monaco. |
| GLOBETROTTER | Bronze | Win at 10 different circuits. |
| GRAND TOUR | Silver | Win at 24 different circuits. |
| TIME TRAVELLER | Silver | Win in five different seasons. |
| HOMETOWN HERO | Bronze | Win at your team's home race (Ferrari: Monza or Imola; the British-based teams: Silverstone; Racing Bulls: Imola; Haas and Cadillac: Austin). |
| CENTURION | Gold | Finish 100 races. |
| PODIUM COLLECTOR | Bronze | Finish on the podium 25 times. |
| IRON MAN | Bronze | Finish 10 races in a row. |
| SURVIVOR | Bronze | Finish a race that five or more rivals didn't. |
| LEADER OF THE PACK | Silver | Lead 100 laps. |
| CHARGE | Bronze | Finish 10 or more places higher than you started. |
| LAST-LAP HERO | Silver | Win from P2 or lower with one lap to go. |
| PODIUM RUN | Silver | Finish on the podium five races in a row. |
| COMEBACK KID | Gold | Win after being P20 or lower at the end of a lap. |
| MARATHON MAN | Silver | Finish a race of 300 km or more. |
| TEAMMATE DESTROYER | Silver | Finish ahead of your teammate in 10 races. |
| JOURNEYMAN | Silver | Win with five different teams. |
| LONE WOLF | Silver | Win while your teammate finishes outside the top 10. |
| LOYALTY | Silver | Win 20 races with the same team. |
| ROOKIE SENSATION | Bronze | Win a race in the first season of a career. |
| BACK TO BACK | Gold | Win the drivers' title in consecutive seasons. |
| WORLD CHAMPION | Gold | Win a drivers' title in a career. |
| GIANT KILLER | Silver | Win a drivers' title with a team that started the season in the bottom three. |
| CONSTRUCTORS' CHAMPION | Gold | Win the constructors' title in My Team. |
| HALL OF FAME | Gold | Unlock every other trophy. |

**Seasons:** a tile for every season you have installed. It lights when you win a race in that season, and turns gold when you win that season's drivers' title in a career. Season tiles don't count towards Hall of Fame, since everyone has different seasons installed.

## What counts

- Race sessions (sprints included) in Grand Prix, Instant Race, Driver Career and My Team.
- Not Time Trial, split screen, co-op careers, multiplayer rooms or online sessions.
- Races of at least 25% distance by default (you can choose **Any length** in the settings).
- A restarted race or one you quit doesn't count. A race you retire from counts as a finish you didn't make.
- Wet race: you ran intermediates or wets, or the track was wet, for at least half of your laps.
- Career titles need you to have raced at least half of that season's rounds with Trophy Cabinet installed.
- Works with any seasons and tracks the game has loaded: circuits, teams and seasons are read from the game.
- Seasons count by year: a career season by its year, a Grand Prix by the year of the season box you picked (the game's own boxes included). Time Traveller and the season tiles use the same years.
- A trophy unlocks once the race result is final: every car classified and your result settled. If a late change to the result takes a trophy away, it is removed from the cabinet.
- Survivor counts rivals who retired, were disqualified or weren't classified.

## The cabinet

Open **TROPHY CABINET** on the main menu. Sections run down the left (Wins, Perfection, Places, Milestones, Rivals, Career, Hall of Fame, Seasons, Tracks, Stats), trophies fill the middle, and the selected trophy's details sit on the right.

**Tracks** is your track diary: every circuit you've raced, with your wins, podiums, best finish, poles and fastest laps there, your last result and the trophies you earned there.

**Stats** shows your totals (races, wins, podiums, poles, laps led, fastest laps, wet wins, km driven), your favourites (most-raced track, best track, best team) and your best streaks, all from the races Trophy Cabinet has counted.

- **Keyboard:** arrow keys or WASD to move, Tab / Shift+Tab, Q / E or Page Up / Page Down to change section, Esc to go back.
- **Mouse:** click a section, a trophy, a track or a stat; click MORE ABOVE / MORE BELOW to scroll.
- **Controller:** d-pad to move, LB / RB to change section, B to go back.

## Settings (ADDON SETTINGS)

- **Notifications**: the trophy card, the race notification and the results popup. Off still records everything.
- **Next up card**: after a race that earns no trophy, a card shows the one you're closest to (on by default).
- The card has its own entry, **Trophy card**, in the game's HUD editor: move it, resize it or switch it off there.
- **Minimum race length**: 25% or longer (default), or Any length.
- **Detailed log**: writes every trophy's verdict after each race to the Swofty log, for bug reports.

## Your data

Everything is kept in plain text in Trophy Cabinet's addon storage (`races.csv`, `laps_led.csv`, `trophies.csv`, `careers/`). The launcher keeps it through updates and when you switch profiles.

## For testers

Two switch files in `<Swofty data folder>\addon-storage\moorzii.trophy-cabinet\` help testing. Races played with either one are marked as tests and never reach your real cabinet:

- `dev_preview.txt`: the screen shows every trophy unlocked.
- `dev_any_length.txt`: 1-lap races count (as tests).

## Changelog

### 1.2.0

- New TRACKS section: your track diary, with your record at every circuit you've raced, your last result there and the trophies you earned there.
- New NEXT UP card: after a race that earns no trophy, a card shows the one you're closest to (switch it off in ADDON SETTINGS).
- Hall of Fame now counts every trophy you've kept, even one your race history can no longer show.
- Fix: Hometown Hero can now be earned with Racing Bulls (Imola) and Cadillac (Austin). If you've already won there with them, it unlocks when you load 1.2.
- Fix: Best Team in STATS shows Racing Bulls and Cadillac by name.

### 1.1.0

- 10 new trophies (40 in all): Pole Sitter, Unstoppable, Storm Chaser, Clean Streak, Hometown Hero, Podium Run, Comeback Kid, Marathon Man, Lone Wolf and Loyalty. Anything your race history already earns unlocks quietly the first time you load 1.1.
- A new STATS section in the cabinet.
- Hall of Fame now means every other trophy (39). If you earned it in 1.0, it stays earned and says so.
- Lone Wolf counts from new races only (1.0 didn't record where your teammate finished).

### 1.0.0

- First release: 30 trophies in three tiers, season trophies for every installed season, the trophy card, and the cabinet on the main menu.
