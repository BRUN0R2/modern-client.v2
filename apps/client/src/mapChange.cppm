// SPDX-FileCopyrightText: 2026 Modern-Client.v2 contributors
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Rook-Plugin-Exception

/// How the map the client plays changes (docs/12-ui-hud-and-console.md, section 4, the loading screen):
/// `map` and `nav_generate` ask for a map, a frame tells that it is loading, the next loads it and plays it,
/// and `disconnect` leaves the map played.
export module app.client:mapChange;

import std;
import nx.core;
import nx.console;
import :client;
import :agentMeshes;

export namespace app {

/// Where a map asked for is on its way to be played.
enum class MapAskedStage : std::uint8_t {
    Asked,       ///< The frame drawn next tells that it is loading.
    ToldLoading, ///< A frame told so: the next one loads it, holding the frames for as long as it takes.
};

/// What the client plays from the frame's switch on (MapChange::switchMap).
enum class MapSwitch : std::uint8_t {
    Stay,  ///< What it played: a map, or none.
    Play,  ///< The map just loaded.
    Leave, ///< No map: `disconnect` left the map played.
};

/// What loading a map does, step by step, in their order: what the loading screen tells.
enum class LoadingStage : std::uint8_t {
    Map,        ///< Reads its BSP and builds its hulls.
    Game,       ///< Starts its game and joins the player.
    Level,      ///< Reads its models, textures and sounds.
    Navigation, ///< Waits for its agents' mesh.
    Scene,      ///< Puts it on the GPU, as the first frame of it is drawn.
    Count,
};

/// The share of the loading done once the steps before `stage` are, from 0 to 1.
[[nodiscard]] constexpr auto loadingShareOf(LoadingStage stage) noexcept -> float {
    return static_cast<float>(std::to_underlying(stage)) /
           static_cast<float>(std::to_underlying(LoadingStage::Count));
}

/// What a step of loading a map gave: the stage it goes on with, or the map loaded.
template <typename Played>
using MapLoadStep = std::variant<LoadingStage, std::unique_ptr<Played>>;

/// What loads a map asked for, a step at a time, a frame each: the map `name`, its agents' mesh read from
/// the cache or not as `kept` says, from its first step when `begins` (one asked for in place of another
/// starts over). Errors: those of the command that asked for it.
template <typename Played>
using MapLoader = std::move_only_function<nx::Result<MapLoadStep<Played>, nx::console::ConsoleError>(
    std::string_view name, KeptMesh kept, bool begins)>;

/// The map the client plays, `Played` (a Session), and how it changes as the console's `map`, `nav_generate`
/// and `disconnect` ask. A frame carries a change out in this order, as the client's run does:
///  1. loadAsked(): the map a frame told loading is loaded, to be played from this frame;
///  2. the console's commands run, but those that follow a change of the map played: the console holds them
///     (nx::console::Console::hold), whoever runs it, until the change is made;
///  3. switchMap(), when switchDue() says that one is due: the client plays what was asked for from now on,
///     and the commands held run from the next frame on, on the map played (played());
///  4. frameShown(): the frame drawn told that the map asked for is loading.
/// A template so that what a map played is does not matter to how it changes: the tests change stand-ins of
/// no game. It stays where it is made: the console's commands point into it.
template <typename Played>
class MapChange {
public:
    /// Loads the maps asked for with `loader`.
    explicit MapChange(MapLoader<Played> loader) noexcept : load{std::move(loader)} {}

    MapChange(const MapChange&) = delete;
    auto operator=(const MapChange&) -> MapChange& = delete;
    MapChange(MapChange&&) = delete;
    auto operator=(MapChange&&) -> MapChange& = delete;
    ~MapChange() = default;

    /// Registers in `console` `map`, which asks for a map, `nav_generate`, which asks for the map played
    /// again, its agents' mesh built again, and `disconnect`, which leaves the map played. Errors:
    /// SettingsUnavailable, with the cause.
    [[nodiscard]] auto registerCommands(nx::console::Console& console) -> nx::Result<void, ClientError> {
        using nx::console::CommandLine;
        using nx::console::Console;
        using nx::console::ConsoleError;
        for (auto&& registered : {
                 console.registerCommand(
                     {.name = "map", .description = "Plays a map: map <name>."},
                     [this](Console& asking, const CommandLine& line) -> nx::Result<void, ConsoleError> {
                         if (line.arguments().size() != 1) {
                             return nx::fail(ConsoleError::InvalidArguments, "usage: map <name>");
                         }
                         ask(line.arguments().front(), KeptMesh::Read, asking);
                         return {};
                     }),
                 console.registerCommand(
                     {
                         .name = "nav_generate",
                         .description =
                             "Builds the agents' navigation mesh of the map again, the cache's left "
                             "aside, and plays the map again on it.",
                     },
                     [this](Console& asking, const CommandLine& line) -> nx::Result<void, ConsoleError> {
                         if (!line.arguments().empty()) {
                             return nx::fail(ConsoleError::InvalidArguments, "usage: nav_generate");
                         }
                         if (!playing) {
                             return nx::fail(ConsoleError::CommandFailed, "nav_generate: load a map first");
                         }
                         // As Condition Zero restarts the game once it analyzed a map.
                         ask(playing->name, KeptMesh::Ignored, asking);
                         return {};
                     }),
                 console.registerCommand(
                     {.name = "disconnect", .description = "Leaves the map played."},
                     [this](Console& asking, const CommandLine&) -> nx::Result<void, ConsoleError> {
                         leave(asking);
                         return {};
                     }),
             }) {
            if (!registered) {
                return nx::fail(ClientError::SettingsUnavailable, registered.error());
            }
        }
        return {};
    }

    /// The map the frames play, and the console's commands act on, as a change of it holds those that follow
    /// until it is made; none on the menu.
    [[nodiscard]] auto played() const noexcept -> Played* { return playing ? playing->map.get() : nullptr; }

    /// The name of the map asked for, while it is on its way; none else.
    [[nodiscard]] auto askedMap() const noexcept -> std::optional<std::string_view> {
        if (!asked) {
            return std::nullopt;
        }
        return asked->name;
    }

    /// What the loading of the map asked for does next, while it is on its way.
    [[nodiscard]] auto loadingStage() const noexcept -> std::optional<LoadingStage> {
        if (!asked) {
            return std::nullopt;
        }
        return asked->loading;
    }

    /// Whether a map is being loaded, a step each frame: what was played waits for it.
    [[nodiscard]] auto isLoading() const noexcept -> bool {
        return asked && asked->stage == MapAskedStage::ToldLoading;
    }

    /// Stops loading the map asked for, logged: the client stays where it was, and the commands that
    /// followed it no longer wait. Whether one was on its way.
    auto cancelAsked() -> bool {
        if (!asked) {
            return false;
        }
        nx::log::info(kLog, "stopped loading the map {}", asked->name);
        asked.reset();
        return true;
    }

    /// Takes the next step of loading the map asked for, once a frame told that it is loading: once it is
    /// loaded, it is played from this frame's switch, logged, the commands that follow it held until then.
    /// One that cannot be loaded leaves the client where it was, and its commands no longer wait. Errors:
    /// those of the loader.
    [[nodiscard]] auto loadAsked() -> nx::Result<void, nx::console::ConsoleError> {
        if (!asked || asked->stage != MapAskedStage::ToldLoading) {
            return {};
        }
        const bool begins = !asked->hasBegun;
        if (begins) {
            nx::log::info(kLog, "loading the map {}", asked->name);
        }
        asked->hasBegun = true;
        auto step = load(asked->name, asked->kept, begins);
        if (!step) {
            asked.reset(); // its hold ends: the commands run where it was
            return std::unexpected{std::move(step.error())};
        }
        if (const auto* const next = std::get_if<LoadingStage>(&*step)) {
            asked->loading = *next;
            return {};
        }
        AskedMap map = *std::exchange(asked, std::nullopt);
        auto made = std::get<std::unique_ptr<Played>>(std::move(*step));
        due = DueSwitch{
            .kind = MapSwitch::Play,
            .loaded = PlayedMap{.name = std::move(map.name), .map = std::move(made)},
            .hold = std::move(map.hold),
        };
        return {};
    }

    /// What the frame's switch plays from now on.
    [[nodiscard]] auto switchDue() const noexcept -> MapSwitch { return due ? due->kind : MapSwitch::Stay; }

    /// Plays from now on what is due (switchDue), which is logged: the map loaded, or none. The map played
    /// before goes, and the commands held for the change run from the console's next run. Expects a switch
    /// due.
    void switchMap() {
        nx::expects(due.has_value(), "MapChange::switchMap: a switch is due");
        DueSwitch made = *std::exchange(due, std::nullopt);
        if (made.kind == MapSwitch::Play) {
            nx::log::info(kLog, "playing the map {}", made.loaded->name);
        } else if (playing) {
            nx::log::info(kLog, "left the map {}", playing->name);
        }
        playing = std::move(made.loaded);
    }

    /// The frame drawn told that the map asked for is loading, or none did while the window shows none: the
    /// next frame loads it.
    void frameShown() noexcept {
        if (asked) {
            asked->stage = MapAskedStage::ToldLoading;
        }
    }

private:
    /// A map played, or loaded to be: its name, as it was asked for.
    struct PlayedMap {
        std::string name;
        std::unique_ptr<Played> map;
    };

    /// A map asked for: its name, whether its agents' mesh is read from the cache, and the hold of the
    /// console's commands that follow it.
    struct AskedMap {
        std::string name;
        KeptMesh kept = KeptMesh::Read;
        MapAskedStage stage = MapAskedStage::Asked;
        nx::console::CommandHold hold;
        bool hasBegun = false;                    ///< Whether its loading took its first step.
        LoadingStage loading = LoadingStage::Map; ///< What its loading does next.
    };

    /// The switch due at this frame's: what it plays from then on, the map loaded for it to play, and the
    /// hold of the console's commands that follow the change, which ends once it is made.
    struct DueSwitch {
        MapSwitch kind = MapSwitch::Play;
        std::optional<PlayedMap> loaded; ///< For Play.
        nx::console::CommandHold hold;
    };

    static constexpr nx::log::Category kLog{"client"};

    /// Asks for the map `name`, its agents' mesh read from the cache or not as `kept` says, in place of one
    /// asked for before: the next frame tells that it is loading, the one after loads it, and `console`
    /// holds the commands that follow until then.
    void ask(std::string name, KeptMesh kept, nx::console::Console& console) {
        asked = AskedMap{.name = std::move(name), .kept = kept, .hold = console.hold()};
    }

    /// Leaves the map played from this frame's switch, as the original leaves a game, `console` holding the
    /// commands that follow until then; nothing without one.
    void leave(nx::console::Console& console) {
        if (!playing) {
            return;
        }
        due = DueSwitch{.kind = MapSwitch::Leave, .loaded = std::nullopt, .hold = console.hold()};
    }

    MapLoader<Played> load;
    std::optional<PlayedMap> playing; ///< None on the menu.
    std::optional<DueSwitch> due;     ///< None while what is played stays.
    std::optional<AskedMap> asked;    ///< While it is on its way.
};

} // namespace app
