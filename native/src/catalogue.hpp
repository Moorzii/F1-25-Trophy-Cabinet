// The 25 trophies, in the order the screen lists them. Ids are stable storage keys: never rename one.
#pragma once
#include <array>
#include <string_view>

namespace tc {

enum class Category { wins, perfection, places, milestones, rivals, career, meta };

struct Trophy {
    std::string_view id, name, description;
    Category category;
    int target; // 0: a yes/no trophy; otherwise the counter's goal
};

inline constexpr std::array<Trophy, 25> kTrophies{{
    // Wins
    {"maiden_win", "MAIDEN WIN", "Win a race.", Category::wins, 0},
    {"double_digits", "DOUBLE DIGITS", "Win 10 races.", Category::wins, 10},
    {"hat_trick", "HAT-TRICK", "Win three races in a row.", Category::wins, 0},
    {"from_the_back", "FROM THE BACK", "Win from P15 or lower on the grid.", Category::wins, 0},
    {"phoenix", "PHOENIX", "Win after being P10 or lower at the end of a lap.", Category::wins, 0},
    {"rain_master", "RAIN MASTER", "Win a wet race.", Category::wins, 0},
    // Perfection
    {"grand_slam", "GRAND SLAM", "Start from P1, win, set the fastest lap and lead every lap.", Category::perfection, 0},
    {"lights_to_flag", "LIGHTS TO FLAG", "Win and lead every lap.", Category::perfection, 0},
    {"clean_sheet", "CLEAN SHEET", "Finish a race with no warnings or penalties.", Category::perfection, 0},
    {"purple_patch", "PURPLE PATCH", "Set the fastest lap in 10 races.", Category::perfection, 10},
    // Places
    {"monaco_crown", "MONACO CROWN", "Win at Monaco.", Category::places, 0},
    {"globetrotter", "GLOBETROTTER", "Win at 10 different circuits.", Category::places, 10},
    {"grand_tour", "GRAND TOUR", "Win at 24 different circuits.", Category::places, 24},
    {"time_traveller", "TIME TRAVELLER", "Win in five different seasons.", Category::places, 5},
    // Milestones
    {"centurion", "CENTURION", "Finish 100 races.", Category::milestones, 100},
    {"podium_collector", "PODIUM COLLECTOR", "Finish on the podium 25 times.", Category::milestones, 25},
    {"iron_man", "IRON MAN", "Finish 10 races in a row.", Category::milestones, 0},
    {"leader_of_the_pack", "LEADER OF THE PACK", "Lead 100 laps.", Category::milestones, 100},
    {"charge", "CHARGE", "Finish 10 or more places higher than you started.", Category::milestones, 0},
    // Rivals
    {"teammate_destroyer", "TEAMMATE DESTROYER", "Finish ahead of your teammate in 10 races.", Category::rivals, 10},
    {"journeyman", "JOURNEYMAN", "Win with five different teams.", Category::rivals, 5},
    // Career
    {"world_champion", "WORLD CHAMPION", "Win a drivers' title in a career.", Category::career, 0},
    {"giant_killer", "GIANT KILLER", "Win a drivers' title with a team that started the season in the bottom three.",
     Category::career, 0},
    {"constructors_champion", "CONSTRUCTORS' CHAMPION", "Win the constructors' title in My Team.", Category::career, 0},
    // Meta
    {"hall_of_fame", "HALL OF FAME", "Unlock every other trophy.", Category::meta, 0},
}};

inline const Trophy *find_trophy(std::string_view id)
{
    for (const Trophy &t : kTrophies)
        if (t.id == id)
            return &t;
    return nullptr;
}

} // namespace tc
