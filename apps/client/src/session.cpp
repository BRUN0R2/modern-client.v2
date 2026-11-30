// SPDX-FileCopyrightText: 2026 Modern-Client.v2 contributors
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-Rook-Plugin-Exception

module app.client;

import std;
import nx.core;
import nx.jobs;
import nx.game;
import nx.navigation;
import nx.console;
import nx.settings;
import cs.shared;
import cs.server;
import cs.client;

namespace app {

namespace {

constexpr nx::log::Category kLog{"client"};

/// The seeds of the streams the temporary entities and the particles of each map's client draw their
/// chances from.
constexpr std::uint64_t kTempEntitySeed = 0;
constexpr std::uint64_t kParticleSeed = 0;
constexpr std::uint64_t kBloodSeed = 0;

} // namespace

/// Whether the game draws a weapon given heavier than the one held, as `_cl_autowepswitch` says.
auto autoSwitchOf(const nx::settings::PlayerCvars& player) -> cs::AutoSwitch {
    return player.autoWeaponSwitch.value() ? cs::AutoSwitch::ToHeavier : cs::AutoSwitch::Off;
}

SessionLoading::SessionLoading(
    const cs::GameContent& gameContent, std::string_view mapName,
    const nx::settings::PlayerCvars& playerCvars, const cs::GameCvars& rules, nx::jobs::JobSystem& workers,
    const nx::Result<nx::game::NavigationData, nx::console::ConsoleError>& navigationData, KeptMesh keptMesh)
    : content{&gameContent}, name{mapName}, player{&playerCvars}, cvars{&rules}, jobs{&workers},
      navigation{&navigationData}, kept{keptMesh} {}

auto SessionLoading::step() -> nx::Result<std::unique_ptr<Session>, nx::console::ConsoleError> {
    const auto failed =
        [this](auto cause) -> nx::Result<std::unique_ptr<Session>, nx::console::ConsoleError> {
        next = LoadingStage::Count;
        return nx::fail(nx::console::ConsoleError::CommandFailed, std::format("map {}", name),
                        std::move(cause));
    };
    switch (next) {
    case LoadingStage::Map: {
        auto loaded = cs::GameMap::load(content->vfs, name);
        if (!loaded) {
            return failed(std::move(loaded.error()));
        }
        map = std::move(*loaded);
        next = LoadingStage::Game;
        return nullptr;
    }
    case LoadingStage::Game: {
        auto started = cs::Game::start(*content, *map, *cvars);
        if (!started) {
            return failed(std::move(started.error()));
        }
        game = std::move(*started);
        joined = game->join(cs::spawnTeam(map->map()), autoSwitchOf(*player), player->name.value());
        agentMesh.emplace(startAgentMesh(*jobs, *game, map->name(), *navigation, kept));
        next = LoadingStage::Level;
        return nullptr;
    }
    case LoadingStage::Level: {
        auto loaded = cs::Level::load(*content, *map); // while the workers build the mesh
        if (!loaded) {
            return failed(std::move(loaded.error()));
        }
        level = std::move(*loaded);
        next = LoadingStage::Navigation;
        return nullptr;
    }
    case LoadingStage::Navigation:
        mesh.emplace(finishAgentMesh(std::move(*agentMesh)));
        agentMesh.reset();
        if (!*mesh) {
            nx::log::warning(kLog, "map {} plays without bots and zombies: {}", name,
                             nx::describe(mesh->error()));
        }
        // The scene is put on the GPU as the first frame of it is drawn: a frame tells it first.
        next = LoadingStage::Scene;
        return nullptr;
    case LoadingStage::Scene:
    case LoadingStage::Count:
        break;
    }
    nx::expects(next == LoadingStage::Scene, "SessionLoading::step: not after it failed or ended");
    next = LoadingStage::Count;
    cs::ClientGame known{level->models(), level->players(), game->snapshotFor(joined)};
    return std::make_unique<Session>(Session{.map = std::move(map),
                                             .level = std::move(level),
                                             .game = std::move(game),
                                             .player = joined,
                                             .client = std::move(known),
                                             .effects = cs::TempEntities{kTempEntitySeed},
                                             .particles = cs::Particles{kParticleSeed},
                                             .blood = cs::BloodEffects{kBloodSeed},
                                             .agentMesh = std::move(*mesh)});
}

} // namespace app
