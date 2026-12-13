// One race session, frame by frame: decides whether the race counts, samples each completed lap and
// settles the result into a RaceRecord. Pure: the glue turns live state into SessionSnap.
#pragma once
#include "records.hpp"

#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace tc {

struct CarSnap {
    uint32_t vehicle = 0;
    bool racer = false, player = false, ai_driving = false;
    int position = 0; // 0: unknown this frame
    int lap = 0;      // the game's counter: 0 on lap 1
    uint8_t result_status = 0;
    std::optional<int> grid;
    std::optional<uint8_t> warnings, track_limit_warnings, drive_through, stop_go;
    std::optional<float> time_penalty_s;
    char tyre = 0; // 0: unknown
    std::string team_key;
};

struct SessionSnap {
    uint32_t type = 0;
    uint8_t game_mode = 0; // 1 Grand Prix, 2 Time Trial
    int player = -1;
    uint32_t generation = 0;
    std::optional<uint32_t> total_laps;
    float track_length_m = 0;
    std::string track;
    std::optional<uint32_t> fastest_lap_vehicle;
    std::optional<float> wetness;
    bool hud_visible = false;
    bool replay = false; // an instant replay or a flashback's replay is on screen
    std::vector<CarSnap> cars;
};

struct Context {
    Mode mode = Mode::gp;
    std::string career_key;
    int season_index = -1, season_year = 0;
    std::string season_key;
    uint32_t humans = 1;
    bool multiplayer_route = false;
    bool in_room = false;
    bool excluded_mode = false; // split screen or online career
    bool any_length = false;
    bool dev = false;
    std::string date, session_id;
    std::optional<uint32_t> teammate_vehicle;
};

enum class NotCounted {
    not_race,
    time_trial,
    no_player,
    coop,
    other_human,
    multiplayer_route,
    in_room,
    excluded_mode,
    too_short,
    unknown_length,
    player_changed,
    restarted,
    quit,
    no_finish_data
};

inline const char *name(NotCounted n)
{
    switch (n) {
    case NotCounted::not_race: return "not a race session";
    case NotCounted::time_trial: return "Time Trial";
    case NotCounted::no_player: return "no player car (split screen or spectating)";
    case NotCounted::coop: return "co-op career";
    case NotCounted::other_human: return "another human-driven car";
    case NotCounted::multiplayer_route: return "reached through a multiplayer or online menu";
    case NotCounted::in_room: return "in a multiplayer room";
    case NotCounted::excluded_mode: return "split screen or online career";
    case NotCounted::too_short: return "shorter than 25% race distance";
    case NotCounted::unknown_length: return "race length unknown";
    case NotCounted::player_changed: return "the player's car changed";
    case NotCounted::restarted: return "restarted";
    case NotCounted::quit: return "quit before the flag";
    case NotCounted::no_finish_data: return "no finishing position";
    }
    return "?";
}

inline constexpr float kMinMetres = 60000.f;
inline constexpr float kWetFraction = 0.5f;
inline constexpr float kWetness = 0.5f;

inline bool is_wet_tyre(char t) { return t == 'I' || t == 'W'; }

// A flow-state name on the way to a multiplayer session: "lobby", "online", "multiplayer" or "network"
// anywhere, or "lan" as a whole CamelCase word (so "StatePlanetSelect" doesn't match).
inline bool multiplayer_state_name(std::string_view name)
{
    std::string low(name);
    for (char &c : low)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    for (std::string_view w : {"lobby", "online", "multiplayer", "network"})
        if (low.find(w) != std::string::npos)
            return true;
    for (size_t i = 0; i + 3 <= name.size(); i++) {
        bool starts = (name[i] == 'L' || (name[i] == 'l' && i == 0)) && (name[i + 1] == 'a' || name[i + 1] == 'A') &&
                      (name[i + 2] == 'n' || name[i + 2] == 'N');
        bool ends = i + 3 == name.size() || std::isupper(static_cast<unsigned char>(name[i + 3])) ||
                    name[i + 3] == '_';
        if (starts && ends)
            return true;
    }
    return false;
}

class RaceTracker {
public:
    void begin(const Context &c)
    {
        *this = RaceTracker();
        ctx_ = c;
        begun_ = true;
    }

    void restart() { restarted_ = true; }

    std::optional<LapLed> frame(const SessionSnap &s)
    {
        if (!begun_ || restarted_)
            return std::nullopt;
        if (s.player < 0)
            return std::nullopt; // loading, or split screen: settle decides from had_player_
        if (!type_seen_) {
            type_seen_ = true;
            type_ = s.type;
        }
        if (s.game_mode == 2)
            time_trial_ = true;
        if (!first_player_)
            first_player_ = uint32_t(s.player);
        else if (*first_player_ != uint32_t(s.player))
            player_changed_ = true;
        if (s.total_laps)
            total_laps_ = s.total_laps;
        if (s.track_length_m > 0)
            track_length_m_ = s.track_length_m;
        if (!s.track.empty())
            track_ = s.track;
        fastest_ = s.fastest_lap_vehicle;

        const CarSnap *me = nullptr;
        for (const CarSnap &c : s.cars) {
            if (c.vehicle == uint32_t(s.player))
                me = &c;
            else if (s.hud_visible && c.racer && !c.ai_driving)
                other_human_ = true;
            if (ctx_.teammate_vehicle && c.vehicle == *ctx_.teammate_vehicle) {
                if (c.position > 0)
                    mate_pos_ = c.position;
                mate_status_ = c.result_status;
            }
        }
        if (!me)
            return std::nullopt;
        had_player_ = true;

        // the result: the last reading wins (the game simulates the rest after the line)
        status_ = me->result_status;
        if (me->position > 0)
            pos_ = me->position;
        if (me->grid)
            grid_ = *me->grid;
        warnings_ = me->warnings;
        track_limits_ = me->track_limit_warnings;
        drive_through_ = me->drive_through;
        stop_go_ = me->stop_go;
        penalty_s_ = me->time_penalty_s;
        if (!me->team_key.empty())
            team_ = me->team_key;

        // laps: a new counter value completes that lap; a lower one is a flashback
        if (!prev_lap_) {
            prev_lap_ = me->lap;
            return std::nullopt;
        }
        if (me->lap != *prev_lap_) {
            if (me->lap > *prev_lap_ && !s.replay && (!total_laps_ || me->lap <= int(*total_laps_)))
                pending_ = me->lap;
            else
                pending_.reset();
            prev_lap_ = me->lap;
            max_lap_ = std::max(max_lap_, me->lap);
        }
        if (pending_ && me->position > 0 && !s.replay) {
            int lap = *pending_;
            pending_.reset();
            samples_[lap] = Sample{me->position, me->tyre, s.wetness};
            if (me->position == 1 && counts_so_far() && emitted_.insert_unique(lap))
                return LapLed{ctx_.dev, ctx_.date, ctx_.session_id, lap};
        }
        return std::nullopt;
    }

    std::variant<RaceRecord, NotCounted> settle()
    {
        detail_.clear();
        std::optional<NotCounted> why = exclusion();
        if (!why && status_ < 3)
            why = NotCounted::quit;
        if (!why && !ctx_.any_length) {
            if (!total_laps_ || track_length_m_ <= 0)
                why = NotCounted::unknown_length;
            else if (length_m() < kMinMetres)
                why = NotCounted::too_short;
        }
        if (!why && pos_ <= 0)
            why = NotCounted::no_finish_data;
        if (why) {
            detail_.push_back(std::string("not counted: ") + name(*why));
            return *why;
        }

        RaceRecord r;
        r.dev = ctx_.dev;
        r.date = ctx_.date;
        r.mode = ctx_.mode;
        r.career_key = ctx_.career_key;
        r.season_index = ctx_.season_index;
        r.season_year = ctx_.season_year;
        r.season_key = ctx_.season_key;
        r.track = track_;
        r.team = team_;
        r.grid = grid_;
        r.finish_pos = pos_;
        r.status = Finish(status_ > 7 ? 7 : status_);
        r.laps = total_laps_ ? std::min(max_lap_, int(*total_laps_)) : max_lap_;
        int wet_tyre = 0, wet_track = 0, n = 0;
        for (const auto &[lap, smp] : samples_) {
            if (lap > r.laps)
                continue;
            n++;
            if (smp.position == 1)
                r.laps_led++;
            r.lowest_pos = std::max(r.lowest_pos, smp.position);
            wet_tyre += is_wet_tyre(smp.tyre);
            wet_track += smp.wetness && *smp.wetness >= kWetness;
        }
        r.wet = n > 0 && (wet_tyre >= n * kWetFraction || wet_track >= n * kWetFraction);
        r.fastest_lap = fastest_ && first_player_ && *fastest_ == *first_player_;
        bool zero = warnings_ == uint8_t(0) && track_limits_ == uint8_t(0) && drive_through_ == uint8_t(0) &&
                    stop_go_ == uint8_t(0) && penalty_s_ && *penalty_s_ == 0.f;
        r.clean = zero && r.status == Finish::finished && total_laps_ && length_m() >= kMinMetres;
        if (!ctx_.teammate_vehicle)
            r.beat_teammate = '-';
        else if (r.status != Finish::finished)
            r.beat_teammate = 'n';
        else if (mate_status_ != 3)
            r.beat_teammate = 'y';
        else
            r.beat_teammate = mate_pos_ > 0 && r.finish_pos < mate_pos_ ? 'y' : 'n';
        r.length_km = length_m() / 1000.f;

        char line[256];
        std::snprintf(line, sizeof line,
                      "counted: grid P%d -> P%d status %d, laps %d, led %d, lowest P%d, FL %s, wet %d/%d tyres %d/%d track, "
                      "clean %s, teammate %c, %.1f km",
                      r.grid, r.finish_pos, int(r.status), r.laps, r.laps_led, r.lowest_pos, r.fastest_lap ? "yes" : "no",
                      wet_tyre, n, wet_track, n, r.clean ? "yes" : "no", r.beat_teammate, r.length_km);
        detail_.push_back(line);
        return r;
    }

    const std::vector<std::string> &detail() const { return detail_; }

private:
    struct Sample {
        int position = 0;
        char tyre = 0;
        std::optional<float> wetness;
    };
    struct LapSet {
        std::vector<int> laps;
        bool insert_unique(int lap)
        {
            if (std::find(laps.begin(), laps.end(), lap) != laps.end())
                return false;
            laps.push_back(lap);
            return true;
        }
    };

    float length_m() const
    {
        if (total_laps_)
            return float(*total_laps_) * track_length_m_;
        return float(max_lap_) * track_length_m_;
    }

    std::optional<NotCounted> exclusion() const
    {
        if (restarted_)
            return NotCounted::restarted;
        if (!had_player_)
            return NotCounted::no_player;
        if (player_changed_)
            return NotCounted::player_changed;
        if (type_ < 15 || type_ > 17)
            return NotCounted::not_race;
        if (time_trial_)
            return NotCounted::time_trial;
        if (ctx_.humans > 1)
            return NotCounted::coop;
        if (ctx_.in_room)
            return NotCounted::in_room;
        if (ctx_.excluded_mode)
            return NotCounted::excluded_mode;
        if (ctx_.multiplayer_route)
            return NotCounted::multiplayer_route;
        if (other_human_)
            return NotCounted::other_human;
        return std::nullopt;
    }

    bool counts_so_far() const
    {
        if (exclusion())
            return false;
        if (ctx_.any_length)
            return true;
        return total_laps_ && track_length_m_ > 0 && length_m() >= kMinMetres;
    }

    Context ctx_;
    bool begun_ = false, restarted_ = false, type_seen_ = false, time_trial_ = false, player_changed_ = false;
    bool other_human_ = false, had_player_ = false;
    uint32_t type_ = 0;
    std::optional<uint32_t> first_player_, total_laps_, fastest_;
    float track_length_m_ = 0;
    std::string track_, team_;
    uint8_t status_ = 0;
    int pos_ = 0, grid_ = 0;
    std::optional<uint8_t> warnings_, track_limits_, drive_through_, stop_go_;
    std::optional<float> penalty_s_;
    int mate_pos_ = 0;
    uint8_t mate_status_ = 0;
    std::optional<int> prev_lap_, pending_;
    int max_lap_ = 0;
    std::map<int, Sample> samples_;
    LapSet emitted_;
    std::vector<std::string> detail_;
};

} // namespace tc
