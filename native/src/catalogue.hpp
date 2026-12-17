// The 40 trophies, in the order the screen lists them. Ids are stable storage keys: never rename one.
#pragma once
#include <array>
#include <string_view>

namespace tc {

enum class Category { wins, perfection, places, milestones, rivals, career, meta, seasons };

// The tier only tints a trophy's icon: everyday, hard, legendary.
enum class Tier { bronze, silver, gold };

struct Trophy {
    std::string_view id, name, description;
    Category category;
    int target; // 0: a yes/no trophy; otherwise the counter's goal
    Tier tier;
};

inline constexpr size_t kTrophyCount = 40;

inline constexpr std::array<Trophy, kTrophyCount> kTrophies{{
    // Wins
    {"maiden_win", "MAIDEN WIN", "Win a race.", Category::wins, 0, Tier::bronze},
    {"double_digits", "DOUBLE DIGITS", "Win 10 races.", Category::wins, 10, Tier::silver},
    {"half_century", "HALF CENTURY", "Win 50 races.", Category::wins, 50, Tier::gold},
    {"hat_trick", "HAT-TRICK", "Win three races in a row.", Category::wins, 0, Tier::silver},
    {"from_the_back", "FROM THE BACK", "Win from P15 or lower on the grid.", Category::wins, 0, Tier::silver},
    {"phoenix", "PHOENIX", "Win after being P10 or lower at the end of a lap.", Category::wins, 0, Tier::bronze},
    {"rain_master", "RAIN MASTER", "Win a wet race.", Category::wins, 0, Tier::bronze},
    {"pole_sitter", "POLE SITTER", "Win from P1 on the grid 10 times.", Category::wins, 10, Tier::bronze},
    {"unstoppable", "UNSTOPPABLE", "Win five races in a row.", Category::wins, 0, Tier::gold},
    {"storm_chaser", "STORM CHASER", "Win five wet races.", Category::wins, 5, Tier::silver},
    // Perfection
    {"grand_slam", "GRAND SLAM", "Start from P1, win, set the fastest lap and lead every lap.", Category::perfection, 0,
     Tier::gold},
    {"lights_to_flag", "LIGHTS TO FLAG", "Win and lead every lap.", Category::perfection, 0, Tier::silver},
    {"clean_sheet", "CLEAN SHEET", "Finish a race with no warnings or penalties.", Category::perfection, 0, Tier::silver},
    {"purple_patch", "PURPLE PATCH", "Set the fastest lap in 10 races.", Category::perfection, 10, Tier::bronze},
    {"clean_streak", "CLEAN STREAK", "Finish five races in a row with no warnings or penalties.", Category::perfection, 0,
     Tier::silver},
    // Places
    {"monaco_crown", "MONACO CROWN", "Win at Monaco.", Category::places, 0, Tier::bronze},
    {"globetrotter", "GLOBETROTTER", "Win at 10 different circuits.", Category::places, 10, Tier::bronze},
    {"grand_tour", "GRAND TOUR", "Win at 24 different circuits.", Category::places, 24, Tier::silver},
    {"time_traveller", "TIME TRAVELLER", "Win in five different seasons.", Category::places, 5, Tier::silver},
    {"hometown_hero", "HOMETOWN HERO", "Win at your team's home race.", Category::places, 0, Tier::bronze},
    // Milestones
    {"centurion", "CENTURION", "Finish 100 races.", Category::milestones, 100, Tier::gold},
    {"podium_collector", "PODIUM COLLECTOR", "Finish on the podium 25 times.", Category::milestones, 25, Tier::bronze},
    {"iron_man", "IRON MAN", "Finish 10 races in a row.", Category::milestones, 0, Tier::bronze},
    {"survivor", "SURVIVOR", "Finish a race that five or more rivals didn't.", Category::milestones, 0, Tier::bronze},
    {"leader_of_the_pack", "LEADER OF THE PACK", "Lead 100 laps.", Category::milestones, 100, Tier::silver},
    {"charge", "CHARGE", "Finish 10 or more places higher than you started.", Category::milestones, 0, Tier::bronze},
    {"last_lap_hero", "LAST-LAP HERO", "Win from P2 or lower with one lap to go.", Category::milestones, 0, Tier::silver},
    {"podium_run", "PODIUM RUN", "Finish on the podium five races in a row.", Category::milestones, 0, Tier::silver},
    {"comeback_kid", "COMEBACK KID", "Win after being P20 or lower at the end of a lap.", Category::milestones, 0,
     Tier::gold},
    {"marathon_man", "MARATHON MAN", "Finish a race of 300 km or more.", Category::milestones, 0, Tier::silver},
    // Rivals
    {"teammate_destroyer", "TEAMMATE DESTROYER", "Finish ahead of your teammate in 10 races.", Category::rivals, 10,
     Tier::silver},
    {"journeyman", "JOURNEYMAN", "Win with five different teams.", Category::rivals, 5, Tier::silver},
    {"lone_wolf", "LONE WOLF", "Win while your teammate finishes outside the top 10.", Category::rivals, 0, Tier::silver},
    {"loyalty", "LOYALTY", "Win 20 races with the same team.", Category::rivals, 20, Tier::silver},
    // Career
    {"rookie_sensation", "ROOKIE SENSATION", "Win a race in the first season of a career.", Category::career, 0,
     Tier::bronze},
    {"back_to_back", "BACK TO BACK", "Win the drivers' title in consecutive seasons.", Category::career, 0, Tier::gold},
    {"world_champion", "WORLD CHAMPION", "Win a drivers' title in a career.", Category::career, 0, Tier::gold},
    {"giant_killer", "GIANT KILLER", "Win a drivers' title with a team that started the season in the bottom three.",
     Category::career, 0, Tier::silver},
    {"constructors_champion", "CONSTRUCTORS' CHAMPION", "Win the constructors' title in My Team.", Category::career, 0,
     Tier::gold},
    // Meta
    {"hall_of_fame", "HALL OF FAME", "Unlock every other trophy.", Category::meta, 0, Tier::gold},
}};

inline const Trophy *find_trophy(std::string_view id)
{
    for (const Trophy &t : kTrophies)
        if (t.id == id)
            return &t;
    return nullptr;
}

} // namespace tc
