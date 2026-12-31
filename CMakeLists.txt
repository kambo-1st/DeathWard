cmake_minimum_required(VERSION 3.20)
project(DeathWard VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(DEATHWARD_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)
option(DEATHWARD_PACKAGED_ASSETS "Load native assets beside the executable, never from the checkout" OFF)
if(DEATHWARD_PACKAGED_ASSETS)
    add_compile_definitions(DEATHWARD_PACKAGED_ASSETS)
endif()
if(MSVC)
    # Preserve the game's UTF-8 text regardless of the Windows system code page.
    add_compile_options(/utf-8)
endif()
if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "raylib platform" FORCE)
    set(GRAPHICS GRAPHICS_API_OPENGL_ES3 CACHE STRING "WebGL 2" FORCE)
    set(BUILD_TESTING OFF CACHE BOOL "Native test executables" FORCE)
    add_compile_options(-fexceptions)
endif()
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
set(SUPPORT_MODULE_RAUDIO ON CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
)

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(nlohmann_json
    URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.11.3
    URL_HASH SHA256=0d8ef5af7f9794e3263480193c491549b2ba6cc74bb018906202ada498a79406)
FetchContent_MakeAvailable(nlohmann_json)
if(NOT EMSCRIPTEN)
    if(MSVC AND CMAKE_MSVC_RUNTIME_LIBRARY AND NOT CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "DLL")
        set(FLTK_MSVC_RUNTIME_DLL OFF CACHE BOOL "" FORCE)
    endif()
    set(FLTK_BUILD_TEST OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_FLUID OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_FLTK_OPTIONS OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_FORMS OFF CACHE BOOL "" FORCE)
    set(FLTK_BUILD_GL OFF CACHE BOOL "" FORCE)
    set(FLTK_BACKEND_WAYLAND OFF CACHE BOOL "" FORCE)
    set(FLTK_USE_PANGO OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(fltk
        URL https://codeload.github.com/fltk/fltk/tar.gz/refs/tags/release-1.4.4
        URL_HASH SHA256=cbf5f7846af596206e8e4489e14c9981f98d7b37168110a00dcd26d8d479a669)
    FetchContent_MakeAvailable(fltk)
endif()
# FLTK owns its uninstall target; raylib detects and reuses an existing target.
FetchContent_MakeAvailable(raylib)
# A missing output must fail initialization instead of succeeding with a silent null device.
target_compile_definitions(raylib PRIVATE MA_NO_NULL)

# A changed persistent type must never silently lose newly added members.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/src/persistence/SnapshotHeaders.txt" SNAPSHOT_HEADERS)
foreach(entry IN LISTS SNAPSHOT_HEADERS)
    string(SUBSTRING "${entry}" 0 64 expected_hash)
    string(SUBSTRING "${entry}" 65 -1 header_path)
    file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/${header_path}" actual_hash)
    if(NOT actual_hash STREQUAL expected_hash)
        message(FATAL_ERROR "Snapshot fields need review: ${header_path}. Run scripts/persistence/generate-fields.py (see d18-live-resume report).")
    endif()
endforeach()

# Live snapshots deliberately reject incompatible development builds. Include
# every gameplay source/header, not just the generated field-layout schema.
file(GLOB_RECURSE EXPEDITION_SOURCES CONFIGURE_DEPENDS src/*.hpp src/*.cpp)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${EXPEDITION_SOURCES})
set(EXPEDITION_IDENTITY "${CMAKE_CXX_COMPILER_ID}/${CMAKE_CXX_COMPILER_VERSION}/${CMAKE_CXX_FLAGS}/${CMAKE_BUILD_TYPE}/${CMAKE_SYSTEM_NAME}")
foreach(source IN LISTS EXPEDITION_SOURCES)
    file(SHA256 "${source}" source_hash)
    string(APPEND EXPEDITION_IDENTITY "${source_hash}")
endforeach()
string(SHA256 EXPEDITION_BUILD "${EXPEDITION_IDENTITY}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/ExpeditionBuild.hpp"
    "#pragma once\ninline constexpr char ExpeditionBuild[]=\"${EXPEDITION_BUILD}\";\n")

add_library(deathward_core
    src/autoplay/Controller.cpp
    src/autoplay/Profile.cpp
    src/autoplay/Session.cpp
    src/overrides/OverrideProfile.cpp
    src/core/GameOverrides.cpp
    src/editor/OverridesEditor.cpp
    src/combat/DevelopmentOverrides.cpp
    src/persistence/ExpeditionSave.cpp
    src/core/BalancePreset.cpp
    src/content/ContentId.cpp
    src/content/Mechanics.cpp
    src/content/EncounterVariants.cpp
    src/combat/Monstro.cpp
    src/combat/Duke.cpp
    src/combat/MonsterBoss.cpp
    src/combat/LokiBoss.cpp
    src/combat/HornfelBoss.cpp
    src/combat/HornfelDecoys.cpp
    src/combat/HornfelEscorts.cpp
    src/combat/RailTraffic.cpp
    src/combat/RoomProps.cpp
    src/combat/EnvironmentActors.cpp
    src/combat/SegmentedBoss.cpp
    src/combat/ShellBoss.cpp
    src/combat/BoomFlies.cpp
    src/combat/BloatBoss.cpp
    src/combat/Charging.cpp
    src/combat/Companions.cpp
    src/combat/Statues.cpp
    src/combat/OwnedComponents.cpp
    src/combat/Behavior.cpp
    src/combat/FireReactions.cpp
    src/combat/Mortality.cpp
    src/combat/LobWalkers.cpp
    src/combat/HeadShooters.cpp
    src/combat/MawFamily.cpp
    src/combat/Spitties.cpp
    src/combat/CardinalWalkers.cpp
    src/combat/Brains.cpp
    src/combat/LinkedHeads.cpp
    src/combat/Babies.cpp
    src/combat/Vis.cpp
    src/combat/Guts.cpp
    src/combat/Mirrors.cpp
    src/combat/Leeches.cpp
    src/combat/Lumps.cpp
    src/combat/RoundWorm.cpp
    src/combat/AdultLeeches.cpp
    src/combat/Dips.cpp
    src/combat/MemBrains.cpp
    src/combat/MasksAndRemnants.cpp
    src/combat/ReturningBodies.cpp
    src/combat/Hosts.cpp
    src/combat/Mushrooms.cpp
    src/combat/TargetHops.cpp
    src/combat/Leapers.cpp
    src/combat/AdaptiveArmor.cpp
    src/combat/Eggies.cpp
    src/combat/BuzzFlies.cpp
    src/combat/Evaders.cpp
    src/combat/Swimmers.cpp
    src/combat/Spiders.cpp
    src/combat/Hardies.cpp
    src/combat/Dannies.cpp
    src/combat/Faceless.cpp
    src/combat/Gapers.cpp
    src/combat/GroundPursuit.cpp
    src/combat/EnemyStatuses.cpp
    src/combat/CreatureCycles.cpp
    src/combat/Champions.cpp
    src/combat/Charm.cpp
    src/combat/BlackGlobin.cpp
    src/combat/LeperFlesh.cpp
    src/combat/Lepers.cpp
    src/combat/RottenGapers.cpp
    src/combat/SmallMaggots.cpp
    src/combat/Headless.cpp
    src/combat/RockSpiders.cpp
    src/combat/SpiderVariants.cpp
    src/combat/LongLegs.cpp
    src/combat/Boils.cpp
    src/combat/Willos.cpp
    src/combat/FireWaves.cpp
    src/combat/Hopping.cpp
    src/cinematic/Cinematic.cpp
    src/world/TownDocument.cpp
    src/world/TownWalkArea.cpp
    src/world/Particles.cpp
    src/world/ObjectAnimation.cpp
    src/world/TownNavigation.cpp
    src/world/HubWorld.cpp
    src/world/Animals.cpp
    src/world/TownCharacters.cpp
    src/world/ArrivalQuest.cpp
    src/world/SaveSlots.cpp
    src/world/FlagCloth.cpp
    src/world/Campaign.cpp
    src/world/Expedition.cpp
    src/world/Dungeon.cpp
    src/world/BlindBend.cpp
    src/world/SecretRoom.cpp
    src/world/RailNetwork.cpp
    src/world/RailArena.cpp
    src/world/FlightNavigation.cpp
    src/world/Breakables.cpp
    src/world/SourceFloorContents.cpp
    src/world/RoomHeartLayouts.cpp
    src/world/FloorDressing.cpp
    src/combat/FloorEncounters.cpp
    src/combat/CanyonBoss.cpp
    src/world/CanyonTerrain.cpp
    src/world/CanyonJunction.cpp
    src/world/CanyonCrossing.cpp
    src/world/plateau/Contours.cpp
    src/world/plateau/Sandstone.cpp
    src/world/plateau/Rim.cpp
    src/world/plateau/Generation.cpp
    src/world/plateau/Bridges.cpp
    src/world/plateau/Movement.cpp
    src/world/CanyonAppearance.cpp
    src/render/CanyonVista.cpp
    src/world/CliffWallTopology.cpp
    src/world/CliffFacetRefinement.cpp
    src/world/CanyonRiver.cpp
    src/world/CanyonCanoe.cpp
    src/world/CanyonRoad.cpp
    src/world/RoomGraph.cpp
    src/combat/PowerupReview.cpp
    src/combat/CoinDonation.cpp
    src/combat/Temperance.cpp
    src/combat/CoinBeggar.cpp
    src/combat/Sacrifice.cpp
    src/combat/YellowPlate.cpp
    src/combat/BloodMachineExplosions.cpp
    src/combat/ShopKeeper.cpp
    src/combat/Pills.cpp
    src/combat/Trinkets.cpp
    src/combat/Keys.cpp
    src/combat/Bombs.cpp
    src/combat/Chests.cpp
    src/combat/RedHeartRewards.cpp
    src/combat/RoomHearts.cpp
    src/combat/PlayerHealth.cpp
    src/combat/Simulation.cpp
    src/combat/CanoeTravel.cpp
    src/combat/Loot.cpp
    src/combat/ShopProgress.cpp
    src/combat/GrabBags.cpp
    src/combat/Batteries.cpp
    src/combat/Shop.cpp
    src/combat/Services.cpp
    src/combat/Dynamite.cpp
    src/combat/SuppliedBombs.cpp
    src/combat/FlyBombs.cpp
    src/combat/EnemyBombs.cpp
    src/combat/Destruction.cpp
    src/combat/ProjectileMotion.cpp
    src/combat/Enemies.cpp
    src/combat/Encounters.cpp
    src/combat/Monsters.cpp
    src/combat/MonsterMovement.cpp
    src/combat/Formations.cpp
    src/combat/Navigation.cpp
    src/items/Items.cpp
    src/items/ItemPools.cpp
)
target_include_directories(deathward_core PUBLIC src PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(deathward_core PRIVATE nlohmann_json::nlohmann_json)
if(NOT EMSCRIPTEN)
    target_link_libraries(deathward_core PRIVATE fltk::fltk)
endif()
target_include_directories(deathward_core SYSTEM PUBLIC ${raylib_SOURCE_DIR}/src)
if(DEATHWARD_PACKAGED_ASSETS)
    # sourceAssetDirectory uses raylib's executable-directory lookup in portable builds.
    target_link_libraries(deathward_core PRIVATE raylib)
endif()
if(EMSCRIPTEN)
    target_compile_definitions(deathward_core PRIVATE DEATHWARD_ASSET_DIR="/assets")
else()
    target_compile_definitions(deathward_core PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
endif()
if(MSVC)
    target_compile_options(deathward_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(deathward_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(DEATHWARD_SANITIZERS AND NOT MSVC)
    target_compile_options(deathward_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(deathward_core PUBLIC -fsanitize=address,undefined)
endif()

file(GLOB animal_models CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/assets/animals"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/animals/*.glb")
add_library(deathward_skinning src/render/SkinnedModel.cpp src/render/ArtWardrobe.cpp)
target_link_libraries(deathward_skinning PUBLIC deathward_core raylib)
add_library(deathward_cloth src/render/FlagCloth.cpp)
target_link_libraries(deathward_cloth PUBLIC deathward_core raylib)
add_library(deathward_particles src/render/ParticleEffects.cpp src/render/RedstoneArt.cpp)
target_link_libraries(deathward_particles PUBLIC deathward_core raylib)
if(EMSCRIPTEN)
    target_compile_definitions(deathward_particles PRIVATE DEATHWARD_ASSET_DIR="/assets")
else()
    target_compile_definitions(deathward_particles PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
endif()
add_library(deathward_mission_lighting src/render/MissionLighting.cpp src/render/GroundSurface.cpp src/render/CanyonWater.cpp)
target_link_libraries(deathward_mission_lighting PUBLIC deathward_core raylib)
add_library(deathward_video src/render/TrailerPlayer.cpp)
target_link_libraries(deathward_video PUBLIC raylib)
function(deathward_assets target)
    target_link_libraries(${target} PRIVATE deathward_skinning deathward_particles deathward_mission_lighting deathward_cloth deathward_video)
    if(EMSCRIPTEN)
        target_compile_definitions(${target} PRIVATE DEATHWARD_ASSET_DIR="/assets")
        return()
    endif()
    target_compile_definitions(${target} PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    if(TARGET deathward_runtime_assets)
        add_dependencies(${target} deathward_runtime_assets)
        return()
    endif()
    # Game and graphics checks share a runtime directory. Stage it once: parallel
    # per-executable copies race on Windows file locks (especially streamed audio).
    add_custom_target(deathward_runtime_assets)
    add_dependencies(${target} deathward_runtime_assets)
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/licenses" "$<TARGET_FILE_DIR:deathward>/assets/licenses"
        VERBATIM)
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/gds" "$<TARGET_FILE_DIR:deathward>/assets/gds"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/mechanics" "$<TARGET_FILE_DIR:deathward>/assets/mechanics"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/visual" "$<TARGET_FILE_DIR:deathward>/assets/visual"
        VERBATIM)
    foreach(ui_file title.ttf body.ttf LICENSE.txt
            deathward-display/DeathWardDisplay-Regular.otf deathward-display/OFL.txt)
        set(ui_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui/${ui_file}")
        get_filename_component(ui_directory "${ui_file}" DIRECTORY)
        add_custom_command(TARGET deathward_runtime_assets POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/ui/${ui_directory}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ui_asset}" "$<TARGET_FILE_DIR:deathward>/assets/ui/${ui_file}"
            VERBATIM)
    endforeach()
    file(GLOB particle_assets CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/particles/*.glb"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/particles/*.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/particles/*.particles"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/particles/*.attachments")
    foreach(particle_asset ${particle_assets})
        get_filename_component(particle_file "${particle_asset}" NAME)
        add_custom_command(TARGET deathward_runtime_assets POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/particles"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${particle_asset}" "$<TARGET_FILE_DIR:deathward>/assets/particles/${particle_file}"
            VERBATIM)
    endforeach()
    file(GLOB_RECURSE audio_assets CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/*.wav" "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/*.ogg" "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/*.f32")
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio" "$<TARGET_FILE_DIR:deathward>/assets/audio"
        VERBATIM)
    foreach(animal_file ${animal_models} town.animals)
        set(animal_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/animals/${animal_file}")
        add_custom_command(TARGET deathward_runtime_assets POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/animals"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${animal_asset}" "$<TARGET_FILE_DIR:deathward>/assets/animals/${animal_file}"
            VERBATIM)
    endforeach()
    set(bandit_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/bandit/bandit.glb")
    foreach(vehicle engine cart ore)
        add_custom_command(TARGET deathward_runtime_assets POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/enemies/quarry"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/enemies/quarry/${vehicle}.glb"
                "$<TARGET_FILE_DIR:deathward>/assets/enemies/quarry/${vehicle}.glb"
            VERBATIM)
    endforeach()
    foreach(enemy_character thug thug_02 thug_headless thug_02_headless frontier_bandit miner)
        add_custom_command(TARGET deathward_runtime_assets POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/enemies/western"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/enemies/western/${enemy_character}.glb"
                "$<TARGET_FILE_DIR:deathward>/assets/enemies/western/${enemy_character}.glb"
            VERBATIM)
    endforeach()
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/props/actor-models"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/gold-pan.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/wood-box.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/mine-timbers.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/wagon-wreck.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/spilled-sacks.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/fallen-tree.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/broken-barrel.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/screening-table.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/camp-bed.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/log-seat.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/camp-cup.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/water-trough.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/hitching-post.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/crate.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/canoe.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/rifle.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/revolver.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/skull.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/bone.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/lantern.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/wheel.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/barrel-cactus.glb"
            "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/actor-models/flower-cactus.glb"
            "$<TARGET_FILE_DIR:deathward>/assets/props/actor-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/enemies/mounted-gun" "$<TARGET_FILE_DIR:deathward>/assets/enemies/mounted-gun"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/familiars/fly-helpers" "$<TARGET_FILE_DIR:deathward>/assets/familiars/fly-helpers"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/pickups/collectible-models" "$<TARGET_FILE_DIR:deathward>/assets/pickups/collectible-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/support-models" "$<TARGET_FILE_DIR:deathward>/assets/props/support-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/breakable-models" "$<TARGET_FILE_DIR:deathward>/assets/props/breakable-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/pickup-models" "$<TARGET_FILE_DIR:deathward>/assets/props/pickup-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/medicine-models" "$<TARGET_FILE_DIR:deathward>/assets/props/medicine-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/hazard-models" "$<TARGET_FILE_DIR:deathward>/assets/props/hazard-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/scene-models" "$<TARGET_FILE_DIR:deathward>/assets/props/scene-models"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/npcs/coin-beggar" "$<TARGET_FILE_DIR:deathward>/assets/npcs/coin-beggar"
        VERBATIM)
    set(cowgirl_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/cowgirl/cowgirl.glb")
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/cowgirl"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${cowgirl_asset}" "$<TARGET_FILE_DIR:deathward>/assets/cowgirl/cowgirl.glb"
        VERBATIM)
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/bandit"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${bandit_asset}" "$<TARGET_FILE_DIR:deathward>/assets/bandit/bandit.glb"
        VERBATIM)
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/pickups" "$<TARGET_FILE_DIR:deathward>/assets/pickups"
        VERBATIM)
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/shop-cart" "$<TARGET_FILE_DIR:deathward>/assets/props/shop-cart"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/mine-portal" "$<TARGET_FILE_DIR:deathward>/assets/props/mine-portal"
        VERBATIM)
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/campfire" "$<TARGET_FILE_DIR:deathward>/assets/props/campfire"
        VERBATIM)
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/pickups/grab-bag"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/pickups/grab-bag/grab-bag.glb" "$<TARGET_FILE_DIR:deathward>/assets/pickups/grab-bag/grab-bag.glb"
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/pickups/battery"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/pickups/battery/battery.glb" "$<TARGET_FILE_DIR:deathward>/assets/pickups/battery/battery.glb"
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/props/donation"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/props/donation/donation.glb" "$<TARGET_FILE_DIR:deathward>/assets/props/donation/donation.glb"
        VERBATIM)
    foreach(western_file western.glb western.catalog crossing.mesh scrub.mesh flag.mesh homestead.mesh overlook.mesh windmill.mesh settlement.mesh)
        set(western_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/western/${western_file}")
        add_custom_command(TARGET deathward_runtime_assets POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/western"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${western_asset}" "$<TARGET_FILE_DIR:deathward>/assets/western/${western_file}"
            VERBATIM)
    endforeach()
    file(GLOB cast_assets CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/cinematic_cast/*.glb")
    add_custom_command(TARGET deathward_runtime_assets POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets/cinematic_cast" "$<TARGET_FILE_DIR:deathward>/assets/cinematic_cast"
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/train_opening"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/assets/train_opening/arrival.cinematic" "$<TARGET_FILE_DIR:deathward>/assets/train_opening/arrival.cinematic" VERBATIM)
    foreach(hub_pack town frontier redstone train_opening)
        foreach(town_file town.glb town.scene town.nav town.labels)
            set(town_asset "${CMAKE_CURRENT_SOURCE_DIR}/assets/${hub_pack}/${town_file}")
            add_custom_command(TARGET deathward_runtime_assets POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:deathward>/assets/${hub_pack}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${town_asset}" "$<TARGET_FILE_DIR:deathward>/assets/${hub_pack}/${town_file}"
                VERBATIM)
        endforeach()
    endforeach()
endfunction()

add_executable(deathward src/main.cpp src/core/FrontEnd.cpp src/audio/AudioSystem.cpp src/audio/MusicDirector.cpp src/cinematic/CinematicAudio.cpp src/editor/CinematicEditor.cpp src/render/PostProcess.cpp src/editor/TownEditor.cpp src/editor/TownEditorAnimals.cpp src/editor/TownEditorNavigation.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp src/render/TownScene.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp)
if(NOT EMSCRIPTEN)
    target_sources(deathward PRIVATE src/autoplay/Headless.cpp src/autoplay/Experiment.cpp src/autoplay/Report.cpp src/autoplay/Replay.cpp)
    set_property(SOURCE src/autoplay/Experiment.cpp src/autoplay/Report.cpp src/autoplay/Replay.cpp APPEND PROPERTY
        INCLUDE_DIRECTORIES "$<TARGET_PROPERTY:nlohmann_json::nlohmann_json,INTERFACE_INCLUDE_DIRECTORIES>")
    set_property(SOURCE src/autoplay/Headless.cpp src/autoplay/Experiment.cpp src/autoplay/Replay.cpp APPEND PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
endif()
# Isolated human-review room. Production movement/input code is reused unchanged.
add_executable(deathward_movement_review EXCLUDE_FROM_ALL tools/movement_review.cpp
    src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp
    src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp
    src/render/CanyonScene.cpp src/render/TownScene.cpp)
target_link_libraries(deathward_movement_review PRIVATE deathward_core raylib)
add_executable(deathward_projectile_review EXCLUDE_FROM_ALL tools/projectile_review.cpp
    src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp
    src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp
    src/render/CanyonScene.cpp src/render/TownScene.cpp)
target_link_libraries(deathward_projectile_review PRIVATE deathward_core raylib)
add_executable(deathward_damage_health_review EXCLUDE_FROM_ALL tools/damage_health_review.cpp
    src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp
    src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp
    src/render/CanyonScene.cpp src/render/TownScene.cpp)
target_link_libraries(deathward_damage_health_review PRIVATE deathward_core raylib)
target_link_libraries(deathward PRIVATE deathward_core raylib)
deathward_assets(deathward)
deathward_assets(deathward_movement_review)
deathward_assets(deathward_projectile_review)
deathward_assets(deathward_damage_health_review)
if(NOT EMSCRIPTEN)
    # Opt-in, disposable hub verification and a single playable sightline study.
    add_executable(deathward_rourke_review EXCLUDE_FROM_ALL tests/rourke_review.cpp tests/act1/runner.cpp
        src/core/FrontEnd.cpp src/audio/AudioSystem.cpp src/audio/MusicDirector.cpp
        src/cinematic/CinematicAudio.cpp src/editor/CinematicEditor.cpp
        src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp
        src/render/Renderer.cpp src/render/CanyonMap.cpp src/render/PlayerModel.cpp
        src/render/AnimalModels.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp src/render/TownScene.cpp)
    target_compile_definitions(deathward_rourke_review PRIVATE ROURKE_REVIEW)
    set_property(SOURCE tests/act1/runner.cpp APPEND PROPERTY INCLUDE_DIRECTORIES
        "${CMAKE_CURRENT_BINARY_DIR}" "$<TARGET_PROPERTY:nlohmann_json::nlohmann_json,INTERFACE_INCLUDE_DIRECTORIES>")
    target_link_libraries(deathward_rourke_review PRIVATE deathward_core raylib)
    deathward_assets(deathward_rourke_review)
endif()
if(EMSCRIPTEN)
    set_target_properties(deathward PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_link_options(deathward PRIVATE
        -sASYNCIFY=1 -sASYNCIFY_STACK_SIZE=262144
        -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456 -sMAXIMUM_MEMORY=2147483648
        -sSTACK_SIZE=8388608 -sDISABLE_EXCEPTION_CATCHING=0 -sFORCE_FILESYSTEM=1
        -sGL_ENABLE_GET_PROC_ADDRESS=1 -sENVIRONMENT=web -sEXIT_RUNTIME=0
        "-sEXPORTED_RUNTIME_METHODS=['callMain','FS','HEAPF32']"
        -lidbfs.js "SHELL:--shell-file '${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html'")
    set(web_assets
        assets/ui/title.ttf assets/ui/body.ttf assets/ui/LICENSE.txt
        assets/ui/deathward-display/DeathWardDisplay-Regular.otf assets/ui/deathward-display/OFL.txt
        assets/bandit/bandit.glb assets/cowgirl/cowgirl.glb assets/western/western.glb assets/western/western.catalog assets/western/crossing.mesh assets/western/scrub.mesh assets/western/flag.mesh assets/western/homestead.mesh assets/western/overlook.mesh assets/western/windmill.mesh assets/western/settlement.mesh
        assets/enemies/quarry/engine.glb assets/enemies/quarry/cart.glb assets/enemies/quarry/ore.glb
        assets/enemies/western/frontier_bandit.glb assets/enemies/western/miner.glb
        assets/enemies/western/thug.glb assets/enemies/western/thug_02.glb
        assets/enemies/western/thug_headless.glb assets/enemies/western/thug_02_headless.glb
        assets/npcs/coin-beggar/miner_01.glb assets/props/actor-models/crate.glb
        assets/props/actor-models/canoe.glb assets/props/actor-models/rifle.glb assets/props/actor-models/revolver.glb
        assets/props/actor-models/skull.glb assets/props/actor-models/bone.glb assets/props/actor-models/lantern.glb
        assets/props/actor-models/wheel.glb
        assets/props/actor-models/gold-pan.glb assets/props/actor-models/wood-box.glb
        assets/props/actor-models/mine-timbers.glb
        assets/props/actor-models/wagon-wreck.glb
        assets/props/actor-models/spilled-sacks.glb
        assets/props/actor-models/fallen-tree.glb
        assets/props/actor-models/broken-barrel.glb
        assets/props/actor-models/screening-table.glb
        assets/props/actor-models/camp-bed.glb
        assets/props/actor-models/log-seat.glb
        assets/props/actor-models/camp-cup.glb
        assets/props/actor-models/water-trough.glb
        assets/props/actor-models/hitching-post.glb
        assets/props/actor-models/barrel-cactus.glb assets/props/actor-models/flower-cactus.glb
        assets/enemies/mounted-gun/carriage.glb assets/enemies/mounted-gun/receiver.glb assets/enemies/mounted-gun/barrel.glb
        assets/familiars/fly-helpers/defensive-bumblebee.glb assets/familiars/fly-helpers/blue-honeybee.glb assets/pickups/collectible-models/eye-lamp.glb
        assets/pickups/collectible-models/lunch-provisions.glb assets/pickups/collectible-models/dinner-bowl.glb assets/pickups/collectible-models/dessert-milk.glb
        assets/pickups/collectible-models/rotten-rations.glb assets/pickups/collectible-models/blood-tonic.glb assets/pickups/collectible-models/iv-infusion.glb assets/pickups/collectible-models/yum-flask.glb
        assets/pickups/collectible-models/sad-onion-bulb.glb assets/pickups/collectible-models/shadow-ward-scroll.glb assets/pickups/collectible-models/screw-hardware-bolt.glb
        assets/pickups/collectible-models/hanger-stirrup.glb assets/pickups/collectible-models/squeezy-rabbit.glb assets/pickups/collectible-models/cancer-crab.glb
        assets/pickups/collectible-models/bogo-tnt-box.glb assets/pickups/collectible-models/breakfast-tonic.glb assets/pickups/collectible-models/sale-register.glb
        assets/pickups/collectible-models/medicine-case.glb assets/pickups/collectible-models/whip-rope.glb assets/pickups/collectible-models/cricket-relic.glb
        assets/props/support-models/coffin.glb assets/props/support-models/coffin-broken.glb
        assets/props/support-models/beggar-cup.glb assets/props/support-models/beggar-cue-token.glb
        assets/props/support-models/miner-hat.glb assets/props/support-models/shop-debris.glb
        assets/props/support-models/blood-pump.glb assets/props/support-models/blood-reservoir.glb assets/props/support-models/blood-pump-broken.glb
        assets/props/breakable-models/clay-pot.glb assets/props/breakable-models/clay-pot-broken.glb
        assets/props/breakable-models/tnt-box.glb assets/props/breakable-models/tnt-box-broken.glb
        assets/props/breakable-models/powder-barrel.glb assets/props/breakable-models/powder-barrel-broken.glb
        assets/props/breakable-models/pack-rat-nest.glb assets/props/breakable-models/tumbleweed-cluster.glb
        assets/props/breakable-models/dried-buffalo-dung.glb
        assets/props/pickup-models/heart-faceted.glb assets/props/pickup-models/heart-faceted-half.glb
        assets/props/pickup-models/coin-1.glb assets/props/pickup-models/coin-5.glb assets/props/pickup-models/coin-10.glb
        assets/props/pickup-models/dynamite-stick.glb
        assets/props/medicine-models/pill-1.glb
        assets/props/medicine-models/pill-2.glb
        assets/props/medicine-models/pill-3.glb
        assets/props/medicine-models/pill-4.glb
        assets/props/medicine-models/pill-5.glb
        assets/props/medicine-models/pill-6.glb
        assets/props/medicine-models/pill-7.glb
        assets/props/medicine-models/pill-8.glb
        assets/props/medicine-models/pill-9.glb
        assets/props/medicine-models/pill-10.glb
        assets/props/medicine-models/pill-11.glb
        assets/props/medicine-models/pill-12.glb
        assets/props/medicine-models/pill-13.glb
        assets/props/medicine-models/temperance-cups.glb
        assets/props/hazard-models/rock-angular.glb assets/props/hazard-models/rock-ore.glb
        assets/props/hazard-models/rock-angular-broken.glb
        assets/props/hazard-models/spikes-iron.glb assets/props/hazard-models/spikes-iron-spent.glb
        assets/props/hazard-models/plate-iron.glb assets/props/hazard-models/plate-iron-spent.glb
        assets/props/scene-models/pedestal-stump.glb assets/props/scene-models/bomb-bundle.glb
        assets/props/scene-models/lantern-post.glb
        assets/props/scene-models/survey-case.glb assets/props/scene-models/story-map.glb
        assets/props/scene-models/evidence-revolver.glb assets/props/scene-models/mission-board.glb
        assets/props/scene-models/bomb-bundle-super.glb assets/props/scene-models/bomb-bundle-hot.glb
        assets/props/scene-models/bomb-bundle-sad.glb assets/props/scene-models/bomb-bundle-brimstone.glb)
    file(GLOB mechanics_assets CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "assets/mechanics/*.mechanics")
    list(APPEND web_assets ${mechanics_assets} assets/visual/canyon.cfg assets/visual/canyon-legacy.cfg)
    file(GLOB web_particles CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "assets/particles/*.glb" "assets/particles/*.png"
        "assets/particles/*.particles" "assets/particles/*.attachments")
    list(APPEND web_assets ${web_particles})
    foreach(animal_file ${animal_models} town.animals)
        list(APPEND web_assets assets/animals/${animal_file})
    endforeach()
    foreach(hub town frontier redstone train_opening)
        foreach(name town.glb town.scene town.nav town.labels)
            list(APPEND web_assets assets/${hub}/${name})
        endforeach()
    endforeach()
    file(GLOB_RECURSE web_audio CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
        "assets/audio/*.wav" "assets/audio/*.ogg" "assets/audio/*.f32")
    list(APPEND web_assets ${web_audio})
    file(GLOB web_cast CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "assets/cinematic_cast/*.glb")
    list(APPEND web_assets ${web_cast} assets/train_opening/arrival.cinematic)
    list(APPEND web_assets assets/pickups/grab-bag/grab-bag.glb assets/pickups/battery/battery.glb assets/props/donation/donation.glb assets/props/campfire/campfire.glb assets/props/shop-cart/shop-cart.glb assets/props/mine-portal/mine-portal.glb assets/pickups/chest/base.glb assets/pickups/chest/lid.glb assets/pickups/key/key.glb)
    foreach(asset IN LISTS web_assets)
        target_link_options(deathward PRIVATE "SHELL:--preload-file '${CMAKE_CURRENT_SOURCE_DIR}/${asset}@/${asset}'")
        set_property(TARGET deathward APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${asset}")
    endforeach()
    set_property(TARGET deathward APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html")
endif()
if(NOT MSVC)
    target_compile_options(deathward PRIVATE -Wall -Wextra -Wpedantic)
    if(EMSCRIPTEN)
        target_compile_options(deathward PRIVATE -Wno-dollar-in-identifier-extension)
    endif()
endif()
include(CTest)
option(DEATHWARD_ART_SAMPLE "Build the isolated, reversible asset art-direction viewer" OFF)
if(DEATHWARD_ART_SAMPLE AND NOT EMSCRIPTEN)
    add_executable(deathward_art_sample EXCLUDE_FROM_ALL tools/art_sample.cpp src/render/PlayerModel.cpp src/render/PostProcess.cpp)
    target_link_libraries(deathward_art_sample PRIVATE deathward_core raylib deathward_skinning deathward_mission_lighting)
    target_compile_definitions(deathward_art_sample PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
endif()
if(NOT EMSCRIPTEN)
    add_executable(deathward_check_mechanics tools/check_mechanics.cpp)
    target_link_libraries(deathward_check_mechanics PRIVATE deathward_core raylib)
    add_executable(deathward_bake_navigation tools/bake_navigation.cpp)
    target_link_libraries(deathward_bake_navigation PRIVATE deathward_core raylib)
    # Read-only native asset inspection; independent from the game and opt-in at build time.
    add_library(deathward_asset_browser_fbx STATIC EXCLUDE_FROM_ALL tools/asset_browser/third_party/ufbx.c)
    set_target_properties(deathward_asset_browser_fbx PROPERTIES C_STANDARD 99)
    add_executable(deathward_asset_browser EXCLUDE_FROM_ALL
        tools/asset_browser/main.cpp tools/asset_browser/AssetInventory.cpp tools/asset_browser/FbxPreview.cpp)
    target_include_directories(deathward_asset_browser PRIVATE tools/asset_browser ${raylib_SOURCE_DIR}/src)
    target_link_libraries(deathward_asset_browser PRIVATE raylib deathward_asset_browser_fbx)
    target_compile_definitions(deathward_asset_browser PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
endif()

if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME enemy_port_coverage COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/scripts/isaac-reference/track-enemies.py --check)
    endif()
    add_executable(deathward_mechanics_tests tests/mechanics_tests.cpp)
    target_link_libraries(deathward_mechanics_tests PRIVATE deathward_core raylib)
    add_test(NAME mechanics_content COMMAND deathward_mechanics_tests)
    add_executable(deathward_expedition_economy_tests tests/expedition_economy_tests.cpp)
    target_link_libraries(deathward_expedition_economy_tests PRIVATE deathward_core)
    add_test(NAME expedition_economy COMMAND deathward_expedition_economy_tests)
    add_test(NAME expedition_services COMMAND deathward_expedition_economy_tests --services-only)
    add_executable(deathward_canyon_boss_tests tests/canyon_boss_tests.cpp)
    target_link_libraries(deathward_canyon_boss_tests PRIVATE deathward_core)
    add_test(NAME canyon_bosses COMMAND deathward_canyon_boss_tests)
    add_executable(deathward_floor_progression_tests tests/floor_progression_tests.cpp)
    target_link_libraries(deathward_floor_progression_tests PRIVATE deathward_core)
    add_test(NAME floor_progression COMMAND deathward_floor_progression_tests)
    # A narrow river edge passed padded placement but blocked a Gaper's body.
    add_test(NAME floor_resident_placement COMMAND deathward_floor_progression_tests --scan-placement 404 404)
    add_executable(deathward_item_build_tests tests/item_build_tests.cpp)
    target_link_libraries(deathward_item_build_tests PRIVATE deathward_core)
    add_test(NAME item_builds COMMAND deathward_item_build_tests)
    add_executable(deathward_destruction_tests tests/destruction_tests.cpp)
    target_link_libraries(deathward_destruction_tests PRIVATE deathward_core)
    add_test(NAME expedition_destruction COMMAND deathward_destruction_tests)
    add_executable(deathward_walk_area_tests tests/walk_area_tests.cpp)
    target_link_libraries(deathward_walk_area_tests PRIVATE deathward_core raylib)
    add_test(NAME walkable_areas COMMAND deathward_walk_area_tests)
    add_executable(deathward_expedition_tests tests/expedition_tests.cpp)
    target_link_libraries(deathward_expedition_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_expedition_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME expedition COMMAND deathward_expedition_tests)
    add_executable(deathward_pacing_tests tests/pacing_tests.cpp)
    target_link_libraries(deathward_pacing_tests PRIVATE deathward_core)
    add_test(NAME expedition_pacing COMMAND deathward_pacing_tests)
    add_executable(deathward_flag_cloth_tests tests/flag_cloth_tests.cpp)
    target_link_libraries(deathward_flag_cloth_tests PRIVATE deathward_core)
    target_include_directories(deathward_flag_cloth_tests SYSTEM PRIVATE ${raylib_SOURCE_DIR}/src/external)
    target_compile_definitions(deathward_flag_cloth_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME flag_cloth COMMAND deathward_flag_cloth_tests)
    # Explicit visual check; ordinary CTest remains independent of a display.
    add_executable(deathward_flag_render_tests tests/flag_render_tests.cpp src/render/TownScene.cpp src/render/PostProcess.cpp)
    target_link_libraries(deathward_flag_render_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_flag_render_tests)
    add_executable(deathward_expedition_save_tests tests/expedition_save_tests.cpp)
    target_link_libraries(deathward_expedition_save_tests PRIVATE deathward_core)
    add_test(NAME expedition_save_resume COMMAND deathward_expedition_save_tests)
    add_executable(deathward_save_slot_tests tests/save_slot_tests.cpp)
    target_link_libraries(deathward_save_slot_tests PRIVATE deathward_core)
    add_test(NAME save_slots COMMAND deathward_save_slot_tests)
    add_executable(deathward_arrival_input_tests tests/arrival_input_tests.cpp src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp src/render/TownScene.cpp)
    target_link_libraries(deathward_arrival_input_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_arrival_input_tests)
    add_executable(deathward_arrival_quest_tests tests/arrival_quest_tests.cpp)
    target_link_libraries(deathward_arrival_quest_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_arrival_quest_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME arrival_quest COMMAND deathward_arrival_quest_tests)
    add_executable(deathward_cinematic_cast_tests tests/cinematic_cast_tests.cpp)
    target_link_libraries(deathward_cinematic_cast_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_cinematic_cast_tests)
    add_executable(deathward_cinematic_tests tests/cinematic_tests.cpp)
    target_link_libraries(deathward_cinematic_tests PRIVATE deathward_core)
    add_test(NAME cinematic_timeline COMMAND deathward_cinematic_tests)
    # Explicit display/audio test; keep ordinary CTest independent of WSLg devices.
    add_executable(deathward_cinematic_editor_tests tests/cinematic_editor_tests.cpp
        src/editor/CinematicEditor.cpp src/cinematic/CinematicAudio.cpp
        src/render/TownScene.cpp src/render/PostProcess.cpp src/render/AnimalModels.cpp)
    target_link_libraries(deathward_cinematic_editor_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_cinematic_editor_tests)
    # Render-only alternatives: a generated instrumented renderer, never used by deathward.
    get_target_property(cliff_game_sources deathward SOURCES)
    list(REMOVE_ITEM cliff_game_sources src/render/CanyonScene.cpp src/main.cpp)
    # Keep the deterministic scene setup, then hand control to ordinary gameplay
    # when explicitly requested in this isolated demo executable.
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp" cliff_main)
    set(cliff_case_setup [=[        if (smoke && std::getenv("DW_CLIFF_SEED")) {
            const auto caseSeed = std::stoull(std::getenv("DW_CLIFF_SEED"));
            const int caseFloor = std::getenv("DW_CLIFF_FLOOR") ? std::stoi(std::getenv("DW_CLIFF_FLOOR")) : 0;
            const int caseRoom = std::getenv("DW_CLIFF_ROOM") ? std::stoi(std::getenv("DW_CLIFF_ROOM")) : 2;
            game.seedText = std::to_string(caseSeed);
            game.run = std::make_unique<dw::Simulation>(caseSeed, 1, game.campaign.data().world,
                dw::MissionTheme::Canyon, true, false, dw::WitnessAccount::None, caseFloor, expeditionPacing);
            if (caseRoom < 0 || caseRoom >= game.run->arena.roomCount()) throw std::runtime_error("Invalid cliff case room");
            game.run->jumpDebug(caseRoom);
            game.run->godMode = true;
            game.run->debugScenario = true;
            game.updateCamera(1);
            std::cout << "CLIFF_CASE seed=" << caseSeed << " floor=" << caseFloor << " room=" << caseRoom
                      << " profile_band=" << game.run->arena.profile.band << '\n';
        }
]=])
    string(REPLACE "        bool artCompare = artPoc;"
        "${cliff_case_setup}        bool artCompare = artPoc;" cliff_main "${cliff_main}")
    string(REPLACE "        bool artCompare = artPoc;"
        "        if (std::getenv(\"DW_CLIFF_INTERACTIVE\") && smoke && scene == \"profile-works\") {\n            smoke = false;\n            game.updateCamera(1);\n            SetWindowTitle(\"DeathWard | Interactive canyon formations demo\");\n            std::cout << \"CLIFF_INTERACTIVE ordinary_gameplay_input=enabled scripted_input=disabled\\n\" << std::flush;\n        }\n        bool artCompare = artPoc;"
        cliff_main "${cliff_main}")
    set(cliff_inspect_camera [=[
            if (const auto inspection = std::getenv("DW_CLIFF_INSPECT_TARGET")) {
                float x = 0, z = 0;
                if (std::sscanf(inspection, "%f,%f", &x, &z) != 2) throw std::runtime_error("Invalid cliff inspection target");
                const Vector3 target{x, 1.5f, z};
                game.camera.target = target;
                game.camera.position = dw::add(target, {14.375f, 18.75f, 14.375f});
            }
]=])
    string(REPLACE "\n            BeginDrawing();\n"
        "\n${cliff_inspect_camera}            BeginDrawing();\n" cliff_main "${cliff_main}")
    # Record uncapped deterministic smoke frames after warm-up. This observes
    # the same start/end boundary as the native game's benchmark mode.
    string(REPLACE "        SetTargetFPS(benchmark ? 0 : 60);"
        "        SetTargetFPS((benchmark || std::getenv(\"DW_CLIFF_FRAME_BENCH\")) ? 0 : 60);"
        cliff_main "${cliff_main}")
    string(REPLACE "            if (benchmark) {\n                timings.push_back"
        "            if (std::getenv(\"DW_CLIFF_FRAME_BENCH\") && frame >= 120) std::cout << \"CLIFF_FRAME sample=\" << frame-120 << \" ms=\" << std::chrono::duration<double, std::milli>(end-start).count() << '\\n';\n            if (benchmark) {\n                timings.push_back"
        cliff_main "${cliff_main}")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/CliffExperimentMain.cpp"
        "#include <cstdlib>\n#include <cstdio>\n${cliff_main}")
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/render/CanyonScene.cpp" cliff_scene)
    string(REPLACE "canyonAppearance_ = buildCanyonAppearance(arena, parameters);"
        "canyonAppearance_ = cliffExperimentAppearance(arena, parameters);" cliff_scene "${cliff_scene}")
    string(REPLACE "void WesternScene::drawTerrainOutlines() {"
        "void WesternScene::drawTerrainOutlines() { cliffExperimentWire();" cliff_scene "${cliff_scene}")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/CliffExperimentScene.cpp"
        "#include \"CliffExperiments.hpp\"\n${cliff_scene}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/render/CanyonScene.cpp src/main.cpp)
    option(DEATHWARD_CLIFF_REGION_EXPERIMENT "Build connected plateau region experiment (local Boost headers)" OFF)
    if(DEATHWARD_CLIFF_REGION_EXPERIMENT)
        find_package(Boost REQUIRED)
    endif()
    option(DEATHWARD_CLIFF_BOOLEAN_EXPERIMENT "Build rejected experimental solid-union backend" OFF)
    if(DEATHWARD_CLIFF_BOOLEAN_EXPERIMENT)
        # Prototype boolean backend; independently checked after float emission.
        # Normalize projected silhouettes with binary-scaled integer clipping.
        # Decimal CrossSection scaling would perturb the actual core border.
        set(MANIFOLD_CROSS_SECTION OFF CACHE BOOL "" FORCE)
        set(MANIFOLD_CBIND OFF CACHE BOOL "" FORCE)
        set(CLIPPER2_UTILS OFF CACHE BOOL "" FORCE)
        set(CLIPPER2_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(CLIPPER2_TESTS OFF CACHE BOOL "" FORCE)
        set(CLIPPER2_USINGZ OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(Clipper2
            URL https://codeload.github.com/AngusJohnson/Clipper2/tar.gz/11ef6ca611a732e7d75fcc1b4abe89387523fa64
            URL_HASH SHA256=edd52de5f99f65a26c537059365dab0d1f1456a6bf942d3e9f16fa9c524e3915
            SOURCE_SUBDIR CPP
        )
        FetchContent_MakeAvailable(Clipper2)
        set(MANIFOLD_TEST OFF CACHE BOOL "" FORCE)
        set(MANIFOLD_PAR OFF CACHE BOOL "" FORCE)
        set(MANIFOLD_STRICT OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(manifold
            URL https://codeload.github.com/elalish/manifold/tar.gz/798d83c8d7fabcddd23c1617097b95ba40f2597c
            URL_HASH SHA256=ed63e2079a0280e11b5de8e17c86d94906dfe1d22294041898d584357765c2e8
        )
        FetchContent_MakeAvailable(manifold)
    endif()
    add_executable(deathward_cliff_alternatives EXCLUDE_FROM_ALL ${cliff_game_sources}
        "${CMAKE_CURRENT_BINARY_DIR}/CliffExperimentMain.cpp" "${CMAKE_CURRENT_BINARY_DIR}/CliffExperimentScene.cpp" tools/cliff_experiments/CliffExperiments.cpp tools/cliff_experiments/PrototypeGeometry.cpp tools/cliff_experiments/RockFormations.cpp tools/cliff_experiments/PlateauSurface.cpp tools/cliff_experiments/PlateauRoof.cpp tools/cliff_experiments/PlateauRegion.cpp tools/cliff_experiments/PlateauChunks.cpp tools/cliff_experiments/PlateauArrangement.cpp tools/cliff_experiments/PlateauTerrainJoin.cpp tools/cliff_experiments/PlateauConnectionAudit.cpp tools/cliff_experiments/FormationScenery.cpp tools/cliff_experiments/FormationComposition.cpp tools/cliff_experiments/FormationSections.cpp tools/cliff_experiments/FormationLocalFrame.cpp)
    target_include_directories(deathward_cliff_alternatives PRIVATE tools/cliff_experiments)
    target_link_libraries(deathward_cliff_alternatives PRIVATE deathward_core raylib)
    deathward_assets(deathward_cliff_alternatives)
    add_executable(deathward_formation_cases EXCLUDE_FROM_ALL
        tools/cliff_experiments/FormationCases.cpp tools/cliff_experiments/FormationSections.cpp)
    target_include_directories(deathward_formation_cases PRIVATE tools/cliff_experiments)
    target_link_libraries(deathward_formation_cases PRIVATE deathward_core raylib)
    # Headless copy of the native seeded preview path, including its audits and replay.
    add_executable(deathward_formation_audit EXCLUDE_FROM_ALL tools/cliff_experiments/FormationAudit.cpp
        tools/cliff_experiments/CliffExperiments.cpp tools/cliff_experiments/PrototypeGeometry.cpp
        tools/cliff_experiments/RockFormations.cpp tools/cliff_experiments/PlateauSurface.cpp tools/cliff_experiments/PlateauRoof.cpp tools/cliff_experiments/PlateauRegion.cpp tools/cliff_experiments/PlateauChunks.cpp tools/cliff_experiments/PlateauArrangement.cpp
        tools/cliff_experiments/PlateauTerrainJoin.cpp tools/cliff_experiments/PlateauConnectionAudit.cpp
        tools/cliff_experiments/FormationScenery.cpp tools/cliff_experiments/FormationComposition.cpp
        tools/cliff_experiments/FormationSections.cpp tools/cliff_experiments/FormationLocalFrame.cpp)
    target_include_directories(deathward_formation_audit PRIVATE src tools/cliff_experiments)
    target_link_libraries(deathward_formation_audit PRIVATE deathward_core raylib)
    # Isolated topology experiment; production terrain never calls this code.
    add_executable(deathward_cliff_topology_study tests/cliff_topology_study.cpp)
    target_link_libraries(deathward_cliff_topology_study PRIVATE deathward_core raylib deathward_mission_lighting)
    target_compile_definitions(deathward_cliff_topology_study PRIVATE DEATHWARD_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_executable(deathward_canyon_geometry_capture tests/canyon_geometry_capture.cpp)
    target_link_libraries(deathward_canyon_geometry_capture PRIVATE deathward_core raylib)
    target_compile_definitions(deathward_canyon_geometry_capture PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_executable(deathward_cliff_facet_refinement_tests tests/cliff_facet_refinement_tests.cpp)
    target_link_libraries(deathward_cliff_facet_refinement_tests PRIVATE deathward_core)
    add_test(NAME cliff_facet_refinement COMMAND deathward_cliff_facet_refinement_tests)
    add_executable(deathward_rock_formations_tests tests/rock_formations_tests.cpp
        tools/cliff_experiments/RockFormations.cpp tools/cliff_experiments/PlateauSurface.cpp tools/cliff_experiments/PlateauRoof.cpp tools/cliff_experiments/PlateauRegion.cpp tools/cliff_experiments/PlateauChunks.cpp tools/cliff_experiments/PlateauArrangement.cpp tools/cliff_experiments/PlateauTerrainJoin.cpp tools/cliff_experiments/PlateauConnectionAudit.cpp tools/cliff_experiments/FormationScenery.cpp tools/cliff_experiments/FormationComposition.cpp tools/cliff_experiments/FormationSections.cpp tools/cliff_experiments/FormationLocalFrame.cpp)
    target_include_directories(deathward_rock_formations_tests PRIVATE tools/cliff_experiments)
    target_link_libraries(deathward_rock_formations_tests PRIVATE deathward_core raylib)
    if(DEATHWARD_CLIFF_REGION_EXPERIMENT)
        foreach(cliff_target deathward_cliff_alternatives deathward_formation_audit deathward_rock_formations_tests)
            target_compile_definitions(${cliff_target} PRIVATE DEATHWARD_CLIFF_REGION_EXPERIMENT=1)
            target_include_directories(${cliff_target} PRIVATE ${Boost_INCLUDE_DIRS})
        endforeach()
    endif()
    if(DEATHWARD_CLIFF_BOOLEAN_EXPERIMENT)
        foreach(cliff_target deathward_cliff_alternatives deathward_formation_audit deathward_rock_formations_tests)
            target_compile_definitions(${cliff_target} PRIVATE DEATHWARD_CLIFF_BOOLEAN_EXPERIMENT=1)
            target_sources(${cliff_target} PRIVATE tools/cliff_experiments/SolidBoolean.cpp tools/cliff_experiments/PreciseFragments.cpp tools/cliff_experiments/PlateauOwnership.cpp)
            target_link_libraries(${cliff_target} PRIVATE manifold Clipper2)
        endforeach()
    endif()
    if(DEATHWARD_CLIFF_BOOLEAN_EXPERIMENT)
        get_target_property(terrain_join_sources deathward_formation_audit SOURCES)
        list(REMOVE_ITEM terrain_join_sources tools/cliff_experiments/FormationAudit.cpp)
        add_executable(deathward_terrain_join_replay EXCLUDE_FROM_ALL
            tools/cliff_experiments/TerrainJoinReplay.cpp ${terrain_join_sources})
        target_include_directories(deathward_terrain_join_replay PRIVATE src tools/cliff_experiments)
        target_compile_definitions(deathward_terrain_join_replay PRIVATE DEATHWARD_CLIFF_BOOLEAN_EXPERIMENT=1)
        if(DEATHWARD_CLIFF_REGION_EXPERIMENT)
            target_compile_definitions(deathward_terrain_join_replay PRIVATE DEATHWARD_CLIFF_REGION_EXPERIMENT=1)
            target_include_directories(deathward_terrain_join_replay PRIVATE ${Boost_INCLUDE_DIRS})
        endif()
        target_link_libraries(deathward_terrain_join_replay PRIVATE deathward_core raylib manifold Clipper2)
    endif()
    add_test(NAME rock_formations COMMAND deathward_rock_formations_tests)
    add_executable(deathward_canyon_appearance_tests tests/canyon_appearance_tests.cpp)
    target_link_libraries(deathward_canyon_appearance_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_canyon_appearance_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME canyon_visual_geometry COMMAND deathward_canyon_appearance_tests)
    add_test(NAME canyon_plant_windows COMMAND deathward_canyon_appearance_tests --plants)
    add_executable(deathward_road_tests tests/road_tests.cpp)
    target_link_libraries(deathward_road_tests PRIVATE deathward_core)
    add_test(NAME canyon_roads COMMAND deathward_road_tests)
    add_executable(deathward_river_tests tests/river_tests.cpp)
    target_link_libraries(deathward_river_tests PRIVATE deathward_core)
    add_test(NAME canyon_rivers COMMAND deathward_river_tests)
    add_executable(deathward_redstone_tests tests/redstone_tests.cpp)
    target_link_libraries(deathward_redstone_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_redstone_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME redstone_hub COMMAND deathward_redstone_tests)
    add_executable(deathward_art_direction_tests tests/art_direction_tests.cpp src/render/TownScene.cpp src/render/PlayerModel.cpp src/render/PostProcess.cpp)
    target_link_libraries(deathward_art_direction_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_art_direction_tests)
    add_executable(deathward_cel_shading_tests tests/cel_shading_tests.cpp src/render/TownScene.cpp src/render/PlayerModel.cpp src/render/PostProcess.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp)
    target_link_libraries(deathward_cel_shading_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_cel_shading_tests)
    add_executable(deathward_redstone_render_tests tests/redstone_render_tests.cpp src/render/TownScene.cpp src/render/PlayerModel.cpp src/render/PostProcess.cpp)
    target_link_libraries(deathward_redstone_render_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_redstone_render_tests)
    add_executable(deathward_building_navigation_tests tests/building_navigation_tests.cpp)
    target_link_libraries(deathward_building_navigation_tests PRIVATE deathward_core)
    add_test(NAME building_navigation COMMAND deathward_building_navigation_tests)
    add_executable(deathward_building_tests tests/building_tests.cpp src/render/TownScene.cpp src/render/PlayerModel.cpp src/render/PostProcess.cpp)
    target_link_libraries(deathward_building_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_building_tests)
    add_executable(deathward_particle_tests tests/particle_tests.cpp)
    target_link_libraries(deathward_particle_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_particle_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME particle_emission COMMAND deathward_particle_tests)
    add_executable(deathward_particle_render_tests tests/particle_render_tests.cpp src/render/TownScene.cpp src/render/PostProcess.cpp)
    target_link_libraries(deathward_particle_render_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_particle_render_tests)
    add_executable(deathward_character_tests tests/character_tests.cpp)
    target_link_libraries(deathward_character_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_character_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME town_characters COMMAND deathward_character_tests)
    add_executable(deathward_character_model_tests tests/character_model_tests.cpp)
    target_link_libraries(deathward_character_model_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_character_model_tests)
    add_executable(deathward_animal_tests tests/animal_tests.cpp)
    target_link_libraries(deathward_animal_tests PRIVATE deathward_core)
    add_test(NAME ambient_animals COMMAND deathward_animal_tests)
    add_executable(deathward_animal_model_tests tests/animal_model_tests.cpp src/render/AnimalModels.cpp)
    target_link_libraries(deathward_animal_model_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_animal_model_tests)
    add_executable(deathward_train_tests tests/train_tests.cpp)
    target_link_libraries(deathward_train_tests PRIVATE deathward_core)
    add_test(NAME train_motion COMMAND deathward_train_tests)
    add_executable(deathward_object_animation_tests tests/object_animation_tests.cpp)
    target_link_libraries(deathward_object_animation_tests PRIVATE deathward_core)
    add_test(NAME object_animation COMMAND deathward_object_animation_tests)
    add_executable(deathward_dynamite_tests tests/dynamite_tests.cpp)
    target_link_libraries(deathward_dynamite_tests PRIVATE deathward_core)
    add_test(NAME player_dynamite COMMAND deathward_dynamite_tests)
    add_executable(deathward_inventory_bomb_tuning_tests tests/inventory_bomb_tuning_tests.cpp)
    target_link_libraries(deathward_inventory_bomb_tuning_tests PRIVATE deathward_core)
    add_test(NAME inventory_bomb_tuning COMMAND deathward_inventory_bomb_tuning_tests)
    add_executable(deathward_powerup_category_tests tests/powerup_category_tests.cpp)
    target_link_libraries(deathward_powerup_category_tests PRIVATE deathward_core)
    add_test(NAME powerup_categories COMMAND deathward_powerup_category_tests)

    add_executable(deathward_cancer_tests tests/cancer_tests.cpp)
    target_link_libraries(deathward_cancer_tests PRIVATE deathward_core)
    add_test(NAME cancer_trinket COMMAND deathward_cancer_tests)

    add_executable(deathward_whip_worm_tests tests/whip_worm_tests.cpp)
    target_link_libraries(deathward_whip_worm_tests PRIVATE deathward_core)
    add_test(NAME whip_worm_trinket COMMAND deathward_whip_worm_tests)

    add_executable(deathward_yum_heart_tests tests/yum_heart_tests.cpp)
    target_link_libraries(deathward_yum_heart_tests PRIVATE deathward_core)
    add_test(NAME yum_heart COMMAND deathward_yum_heart_tests)

    add_executable(deathward_book_of_shadows_tests tests/book_of_shadows_tests.cpp)
    target_link_libraries(deathward_book_of_shadows_tests PRIVATE deathward_core)
    add_test(NAME book_of_shadows COMMAND deathward_book_of_shadows_tests)

    add_executable(deathward_halo_of_flies_tests tests/halo_of_flies_tests.cpp)
    target_link_libraries(deathward_halo_of_flies_tests PRIVATE deathward_core)
    add_test(NAME halo_of_flies COMMAND deathward_halo_of_flies_tests)

    add_executable(deathward_brother_bobby_tests tests/brother_bobby_tests.cpp)
    target_link_libraries(deathward_brother_bobby_tests PRIVATE deathward_core)
    add_test(NAME brother_bobby COMMAND deathward_brother_bobby_tests)

    add_executable(deathward_cricket_head_tests tests/cricket_head_tests.cpp)
    target_link_libraries(deathward_cricket_head_tests PRIVATE deathward_core)
    add_test(NAME cricket_head_treasure COMMAND deathward_cricket_head_tests)

    add_executable(deathward_treasure_upgrade_tests tests/treasure_upgrade_tests.cpp)
    target_link_libraries(deathward_treasure_upgrade_tests PRIVATE deathward_core)
    add_test(NAME treasure_upgrade COMMAND deathward_treasure_upgrade_tests)
    add_executable(deathward_shop_heart_tests tests/shop_heart_tests.cpp)
    target_link_libraries(deathward_shop_heart_tests PRIVATE deathward_core)
    add_test(NAME source_shop_heart COMMAND deathward_shop_heart_tests)
    add_executable(deathward_shop_stock_reference_tests tests/shop_stock_reference_tests.cpp)
    target_link_libraries(deathward_shop_stock_reference_tests PRIVATE deathward_core)
    add_test(NAME source_shop_stock_reference COMMAND deathward_shop_stock_reference_tests)
    add_executable(deathward_shop_soul_heart_tests tests/shop_soul_heart_tests.cpp)
    target_link_libraries(deathward_shop_soul_heart_tests PRIVATE deathward_core)
    add_test(NAME source_shop_soul_heart COMMAND deathward_shop_soul_heart_tests)
    add_executable(deathward_shop_collectible_tests tests/shop_collectible_tests.cpp)
    target_link_libraries(deathward_shop_collectible_tests PRIVATE deathward_core)
    add_test(NAME source_shop_collectibles COMMAND deathward_shop_collectible_tests)
    add_executable(deathward_shop_stock_tests tests/shop_stock_tests.cpp)
    target_link_libraries(deathward_shop_stock_tests PRIVATE deathward_core)
    add_test(NAME source_shop_stock COMMAND deathward_shop_stock_tests)
    add_executable(deathward_shop_key_tests tests/shop_key_tests.cpp)
    target_link_libraries(deathward_shop_key_tests PRIVATE deathward_core)
    add_test(NAME source_shop_key COMMAND deathward_shop_key_tests)
    add_executable(deathward_keyed_door_tests tests/keyed_door_tests.cpp)
    target_link_libraries(deathward_keyed_door_tests PRIVATE deathward_core)
    add_test(NAME keyed_door_spending COMMAND deathward_keyed_door_tests)
    add_executable(deathward_room_lock_policy_tests tests/room_lock_policy_tests.cpp)
    target_link_libraries(deathward_room_lock_policy_tests PRIVATE deathward_core)
    add_test(NAME room_lock_policy COMMAND deathward_room_lock_policy_tests)
    add_executable(deathward_room_review_scan tests/room_review_scan.cpp)
    target_link_libraries(deathward_room_review_scan PRIVATE deathward_core)
    add_executable(deathward_shop_tests tests/shop_tests.cpp)
    target_link_libraries(deathward_shop_tests PRIVATE deathward_core)
    add_test(NAME mission_shop COMMAND deathward_shop_tests)
    add_executable(deathward_money_tests tests/money_tests.cpp)
    target_link_libraries(deathward_money_tests PRIVATE deathward_core)
    add_test(NAME money_pickups COMMAND deathward_money_tests)
    add_executable(deathward_resident_enemies_tests tests/resident_enemies_tests.cpp)
    target_link_libraries(deathward_resident_enemies_tests PRIVATE deathward_core)
    add_test(NAME resident_enemies COMMAND deathward_resident_enemies_tests)
    add_executable(deathward_audio_cue_tests tests/audio_cue_tests.cpp)
    target_link_libraries(deathward_audio_cue_tests PRIVATE deathward_core)
    add_test(NAME audio_presentation COMMAND deathward_audio_cue_tests)
    # Explicit device check; regular CTest remains independent of audio hardware/WSLg.
    add_executable(deathward_audio_tests tests/audio_tests.cpp src/audio/AudioSystem.cpp src/audio/MusicDirector.cpp)
    target_link_libraries(deathward_audio_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_audio_tests)
    add_executable(deathward_monster_tests tests/monster_tests.cpp)
    target_link_libraries(deathward_monster_tests PRIVATE deathward_core)
    add_test(NAME monster_behaviors COMMAND deathward_monster_tests)
    add_executable(deathward_flight_tests tests/flight_tests.cpp)
    target_link_libraries(deathward_flight_tests PRIVATE deathward_core)
    add_test(NAME monster_flight COMMAND deathward_flight_tests)
    add_executable(deathward_formation_tests tests/formation_tests.cpp)
    target_link_libraries(deathward_formation_tests PRIVATE deathward_core)
    add_test(NAME monster_formations COMMAND deathward_formation_tests)
    add_executable(deathward_pattern_tests tests/pattern_tests.cpp)
    target_link_libraries(deathward_pattern_tests PRIVATE deathward_core)
    add_test(NAME monster_patterns COMMAND deathward_pattern_tests)
    add_executable(deathward_source_projectile_tests tests/source_projectile_tests.cpp)
    target_link_libraries(deathward_source_projectile_tests PRIVATE deathward_core)
    add_test(NAME source_projectile_motion COMMAND deathward_source_projectile_tests)
    add_executable(deathward_spitty_tests tests/spitty_tests.cpp)
    target_link_libraries(deathward_spitty_tests PRIVATE deathward_core)
    add_test(NAME spitty_family COMMAND deathward_spitty_tests)
    add_executable(deathward_cardinal_walker_tests tests/cardinal_walker_tests.cpp)
    target_link_libraries(deathward_cardinal_walker_tests PRIVATE deathward_core)
    add_test(NAME cardinal_walkers COMMAND deathward_cardinal_walker_tests)
    add_executable(deathward_brain_tests tests/brain_tests.cpp)
    target_link_libraries(deathward_brain_tests PRIVATE deathward_core)
    add_test(NAME brain COMMAND deathward_brain_tests)
    add_executable(deathward_baby_tests tests/baby_tests.cpp)
    target_link_libraries(deathward_baby_tests PRIVATE deathward_core)
    add_test(NAME baby_family COMMAND deathward_baby_tests)
    add_executable(deathward_vis_tests tests/vis_tests.cpp)
    target_link_libraries(deathward_vis_tests PRIVATE deathward_core)
    add_test(NAME vis_family COMMAND deathward_vis_tests)
    add_executable(deathward_chubber_tests tests/chubber_tests.cpp)
    target_link_libraries(deathward_chubber_tests PRIVATE deathward_core)
    add_test(NAME chubber_family COMMAND deathward_chubber_tests)
    add_executable(deathward_guts_tests tests/guts_tests.cpp)
    target_link_libraries(deathward_guts_tests PRIVATE deathward_core)
    add_test(NAME guts_family COMMAND deathward_guts_tests)
    add_executable(deathward_knight_tests tests/knight_tests.cpp)
    target_link_libraries(deathward_knight_tests PRIVATE deathward_core)
    add_test(NAME knight_lifecycle COMMAND deathward_knight_tests)
    add_executable(deathward_leech_tests tests/leech_tests.cpp)
    target_link_libraries(deathward_leech_tests PRIVATE deathward_core)
    add_test(NAME leech_behavior COMMAND deathward_leech_tests)
    add_executable(deathward_lump_tests tests/lump_tests.cpp)
    target_link_libraries(deathward_lump_tests PRIVATE deathward_core)
    add_test(NAME lump_behavior COMMAND deathward_lump_tests)
    add_executable(deathward_adult_leech_tests tests/adult_leech_tests.cpp)
    target_link_libraries(deathward_adult_leech_tests PRIVATE deathward_core)
    add_test(NAME adult_leech COMMAND deathward_adult_leech_tests)
    add_executable(deathward_dip_variant_tests tests/dip_variant_tests.cpp)
    target_link_libraries(deathward_dip_variant_tests PRIVATE deathward_core)
    add_test(NAME dip_variants COMMAND deathward_dip_variant_tests)
    add_executable(deathward_dinga_tests tests/dinga_tests.cpp)
    target_link_libraries(deathward_dinga_tests PRIVATE deathward_core)
    add_test(NAME dinga_family COMMAND deathward_dinga_tests)
    add_executable(deathward_membrain_tests tests/membrain_tests.cpp)
    target_link_libraries(deathward_membrain_tests PRIVATE deathward_core)
    add_test(NAME membrain_family COMMAND deathward_membrain_tests)

    add_executable(deathward_mirror_tests tests/mirror_tests.cpp)
    target_link_libraries(deathward_mirror_tests PRIVATE deathward_core)
    add_test(NAME mirror_behavior COMMAND deathward_mirror_tests)
    add_executable(deathward_linked_head_tests tests/linked_head_tests.cpp)
    target_link_libraries(deathward_linked_head_tests PRIVATE deathward_core)
    add_test(NAME linked_head COMMAND deathward_linked_head_tests)
    add_executable(deathward_fire_reaction_tests tests/fire_reaction_tests.cpp)
    target_link_libraries(deathward_fire_reaction_tests PRIVATE deathward_core)
    add_test(NAME monster_fire_reactions COMMAND deathward_fire_reaction_tests)
    add_executable(deathward_hop_tests tests/hop_tests.cpp)
    target_link_libraries(deathward_hop_tests PRIVATE deathward_core)
    add_test(NAME monster_hopping COMMAND deathward_hop_tests)
    add_executable(deathward_replacement_tests tests/replacement_tests.cpp)
    target_link_libraries(deathward_replacement_tests PRIVATE deathward_core)
    add_test(NAME monster_replacements COMMAND deathward_replacement_tests)
    add_executable(deathward_monster_boss_tests tests/monster_boss_tests.cpp)
    target_link_libraries(deathward_monster_boss_tests PRIVATE deathward_core)
    add_test(NAME monster_boss_components COMMAND deathward_monster_boss_tests)
    add_executable(deathward_bloat_tests tests/bloat_tests.cpp)
    target_link_libraries(deathward_bloat_tests PRIVATE deathward_core)
    add_test(NAME bloat_boss_and_chargers COMMAND deathward_bloat_tests)
    add_executable(deathward_player_hurt_tests tests/player_hurt_tests.cpp)
    target_link_libraries(deathward_player_hurt_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_player_hurt_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_SOURCE_DIR}")
    add_test(NAME native_player_hurt COMMAND deathward_player_hurt_tests)
    add_executable(deathward_health_gameplay_tests tests/health_gameplay_tests.cpp)
    target_link_libraries(deathward_health_gameplay_tests PRIVATE deathward_core)
    add_test(NAME heart_gameplay COMMAND deathward_health_gameplay_tests)
    foreach(health_effect IN ITEMS blue_fly midas_freeze)
        add_executable(deathward_${health_effect}_tests tests/${health_effect}_tests.cpp)
        target_link_libraries(deathward_${health_effect}_tests PRIVATE deathward_core)
        target_compile_definitions(deathward_${health_effect}_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_SOURCE_DIR}")
        add_test(NAME native_${health_effect} COMMAND deathward_${health_effect}_tests)
    endforeach()
    add_executable(deathward_player_health_tests tests/player_health_tests.cpp)
    target_link_libraries(deathward_player_health_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_player_health_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_SOURCE_DIR}")
    add_test(NAME native_player_health COMMAND deathward_player_health_tests)
    add_executable(deathward_regular_health_tests tests/regular_health_tests.cpp)
    target_link_libraries(deathward_regular_health_tests PRIVATE deathward_core)
    add_test(NAME regular_health_balance COMMAND deathward_regular_health_tests)
    add_executable(deathward_creature_cycle_tests tests/creature_cycle_tests.cpp)
    target_link_libraries(deathward_creature_cycle_tests PRIVATE deathward_core)
    add_test(NAME creature_cycles COMMAND deathward_creature_cycle_tests)
    add_executable(deathward_charger_tests tests/charger_variant_tests.cpp)
    target_link_libraries(deathward_charger_tests PRIVATE deathward_core)
    add_test(NAME charger_variants COMMAND deathward_charger_tests)
    add_executable(deathward_companion_tests tests/companion_tests.cpp)
    target_link_libraries(deathward_companion_tests PRIVATE deathward_core)
    add_test(NAME companion_familiars COMMAND deathward_companion_tests)
    add_executable(deathward_statue_tests tests/statue_tests.cpp)
    target_link_libraries(deathward_statue_tests PRIVATE deathward_core)
    add_test(NAME room_statues COMMAND deathward_statue_tests)
    add_executable(deathward_maw_tests tests/maw_tests.cpp)
    target_link_libraries(deathward_maw_tests PRIVATE deathward_core)
    add_test(NAME maw_attraction COMMAND deathward_maw_tests)
    add_executable(deathward_quake_tests tests/quake_tests.cpp)
    target_link_libraries(deathward_quake_tests PRIVATE deathward_core)
    add_test(NAME quake_waves COMMAND deathward_quake_tests)
    add_executable(deathward_supplied_bomb_tests tests/supplied_bomb_tests.cpp)
    target_link_libraries(deathward_supplied_bomb_tests PRIVATE deathward_core)
    add_test(NAME supplied_bombs COMMAND deathward_supplied_bomb_tests)
    add_executable(deathward_fly_bomb_tests tests/fly_bomb_tests.cpp)
    target_link_libraries(deathward_fly_bomb_tests PRIVATE deathward_core)
    add_test(NAME fly_bombs COMMAND deathward_fly_bomb_tests)
    add_executable(deathward_enemy_bomb_tests tests/enemy_bomb_tests.cpp)
    target_link_libraries(deathward_enemy_bomb_tests PRIVATE deathward_core)
    add_test(NAME enemy_bomb_payloads COMMAND deathward_enemy_bomb_tests)
    add_executable(deathward_rail_tests tests/rail_tests.cpp)
    target_link_libraries(deathward_rail_tests PRIVATE deathward_core)
    add_test(NAME authored_rails COMMAND deathward_rail_tests)
    add_executable(deathward_boom_fly_tests tests/boom_fly_tests.cpp)
    target_link_libraries(deathward_boom_fly_tests PRIVATE deathward_core)
    add_test(NAME boom_flies COMMAND deathward_boom_fly_tests)
    add_executable(deathward_loki_tests tests/loki_tests.cpp)
    target_link_libraries(deathward_loki_tests PRIVATE deathward_core)
    add_test(NAME loki_bosses COMMAND deathward_loki_tests)
    add_executable(deathward_hornfel_tests tests/hornfel_tests.cpp)
    target_link_libraries(deathward_hornfel_tests PRIVATE deathward_core)
    add_test(NAME hornfel_boss COMMAND deathward_hornfel_tests)
    add_executable(deathward_rail_passenger_tests tests/rail_passenger_tests.cpp)
    target_link_libraries(deathward_rail_passenger_tests PRIVATE deathward_core)
    add_test(NAME rail_passengers COMMAND deathward_rail_passenger_tests)
    add_executable(deathward_bony_tests tests/bony_tests.cpp)
    target_link_libraries(deathward_bony_tests PRIVATE deathward_core)
    add_test(NAME bony_regular_enemy COMMAND deathward_bony_tests)
    add_executable(deathward_black_bony_tests tests/black_bony_tests.cpp)
    target_link_libraries(deathward_black_bony_tests PRIVATE deathward_core)
    add_test(NAME black_bony_regular_enemy COMMAND deathward_black_bony_tests)
    add_executable(deathward_mortality_tests tests/mortality_tests.cpp)
    target_link_libraries(deathward_mortality_tests PRIVATE deathward_core)
    add_test(NAME source_immunity_and_lethal_morph COMMAND deathward_mortality_tests)
    add_executable(deathward_lob_walker_tests tests/lob_walker_tests.cpp)
    target_link_libraries(deathward_lob_walker_tests PRIVATE deathward_core)
    add_test(NAME gurgle_splasher_physical_lobs COMMAND deathward_lob_walker_tests)
    add_executable(deathward_crackle_tests tests/crackle_tests.cpp)
    target_link_libraries(deathward_crackle_tests PRIVATE deathward_core)
    add_test(NAME crackle_discrete_fire_jets COMMAND deathward_crackle_tests)
    add_executable(deathward_sub_horf_tests tests/sub_horf_tests.cpp)
    target_link_libraries(deathward_sub_horf_tests PRIVATE deathward_core)
    add_test(NAME sub_horf_reactive COMMAND deathward_sub_horf_tests)
    add_executable(deathward_horf_tests tests/horf_tests.cpp)
    target_link_libraries(deathward_horf_tests PRIVATE deathward_core)
    add_test(NAME horf_stationary_shooting COMMAND deathward_horf_tests)
    add_executable(deathward_buzz_fly_tests tests/buzz_fly_tests.cpp)
    target_link_libraries(deathward_buzz_fly_tests PRIVATE deathward_core)
    add_test(NAME buzzing_flies COMMAND deathward_buzz_fly_tests)
    add_executable(deathward_tainted_pooter_tests tests/tainted_pooter_tests.cpp)
    target_link_libraries(deathward_tainted_pooter_tests PRIVATE deathward_core)
    add_test(NAME tainted_pooter_impacts COMMAND deathward_tainted_pooter_tests)
    add_executable(deathward_evader_tests tests/evader_tests.cpp)
    target_link_libraries(deathward_evader_tests PRIVATE deathward_core)
    add_test(NAME hive_evaders COMMAND deathward_evader_tests)
    add_executable(deathward_nest_tests tests/nest_tests.cpp)
    target_link_libraries(deathward_nest_tests PRIVATE deathward_core)
    add_test(NAME nest_family COMMAND deathward_nest_tests)
    add_executable(deathward_black_globin_tests tests/black_globin_tests.cpp)
    target_link_libraries(deathward_black_globin_tests PRIVATE deathward_core)
    add_test(NAME black_globin_family COMMAND deathward_black_globin_tests)
    add_executable(deathward_leper_flesh_tests tests/leper_flesh_tests.cpp)
    target_link_libraries(deathward_leper_flesh_tests PRIVATE deathward_core)
    add_test(NAME leper_flesh COMMAND deathward_leper_flesh_tests)
    add_executable(deathward_leper_tests tests/leper_tests.cpp)
    target_link_libraries(deathward_leper_tests PRIVATE deathward_core)
    add_test(NAME leper_family COMMAND deathward_leper_tests)
    add_executable(deathward_mulligan_tests tests/mulligan_tests.cpp)
    target_link_libraries(deathward_mulligan_tests PRIVATE deathward_core)
    add_test(NAME mulligan_family COMMAND deathward_mulligan_tests)
    add_executable(deathward_spider_tests tests/spider_tests.cpp)
    target_link_libraries(deathward_spider_tests PRIVATE deathward_core)
    add_test(NAME spider_family COMMAND deathward_spider_tests)
    add_executable(deathward_danny_tests tests/danny_tests.cpp)
    target_link_libraries(deathward_danny_tests PRIVATE deathward_core)
    add_test(NAME danny_family COMMAND deathward_danny_tests)
    add_executable(deathward_faceless_tests tests/faceless_tests.cpp)
    target_link_libraries(deathward_faceless_tests PRIVATE deathward_core)
    add_test(NAME faceless_family COMMAND deathward_faceless_tests)
    add_executable(deathward_gaper_tests tests/gaper_tests.cpp)
    target_link_libraries(deathward_gaper_tests PRIVATE deathward_core)
    add_test(NAME gaper_family COMMAND deathward_gaper_tests)
    add_executable(deathward_rotten_gaper_tests tests/rotten_gaper_tests.cpp)
    target_link_libraries(deathward_rotten_gaper_tests PRIVATE deathward_core)
    add_test(NAME rotten_gaper_family COMMAND deathward_rotten_gaper_tests)
    add_executable(deathward_small_maggot_tests tests/small_maggot_tests.cpp)
    target_link_libraries(deathward_small_maggot_tests PRIVATE deathward_core)
    add_test(NAME small_maggot_family COMMAND deathward_small_maggot_tests)
    add_executable(deathward_headless_tests tests/headless_tests.cpp)
    target_link_libraries(deathward_headless_tests PRIVATE deathward_core)
    add_test(NAME headless_family COMMAND deathward_headless_tests)
    add_executable(deathward_batch2_tests tests/batch2_tests.cpp)
    target_link_libraries(deathward_batch2_tests PRIVATE deathward_core)
    add_test(NAME first_floor_batch2 COMMAND deathward_batch2_tests)
    add_executable(deathward_first_floor_cohort_tests tests/first_floor_cohort_tests.cpp)
    target_link_libraries(deathward_first_floor_cohort_tests PRIVATE deathward_core)
    add_test(NAME first_floor_cohort COMMAND deathward_first_floor_cohort_tests)
    add_executable(deathward_enemy_status_tests tests/enemy_status_tests.cpp)
    target_link_libraries(deathward_enemy_status_tests PRIVATE deathward_core)
    add_test(NAME first_floor_status_effects COMMAND deathward_enemy_status_tests)
    add_executable(deathward_enemy_freeze_tests tests/enemy_freeze_tests.cpp)
    target_link_libraries(deathward_enemy_freeze_tests PRIVATE deathward_core)
    add_test(NAME first_floor_freeze_effect COMMAND deathward_enemy_freeze_tests)
    add_executable(deathward_damage_status_tests tests/damage_status_tests.cpp)
    target_link_libraries(deathward_damage_status_tests PRIVATE deathward_core)
    add_test(NAME first_floor_damage_statuses COMMAND deathward_damage_status_tests)
    add_executable(deathward_enemy_slow_tests tests/enemy_slow_tests.cpp)
    target_link_libraries(deathward_enemy_slow_tests PRIVATE deathward_core)
    add_test(NAME first_floor_slow_effect COMMAND deathward_enemy_slow_tests)
    add_executable(deathward_enemy_shrink_tests tests/enemy_shrink_tests.cpp)
    target_link_libraries(deathward_enemy_shrink_tests PRIVATE deathward_core)
    add_test(NAME first_floor_shrink_effect COMMAND deathward_enemy_shrink_tests)
    add_executable(deathward_enemy_charm_tests tests/enemy_charm_tests.cpp)
    target_link_libraries(deathward_enemy_charm_tests PRIVATE deathward_core)
    add_test(NAME first_floor_charm_effect COMMAND deathward_enemy_charm_tests)
    add_executable(deathward_hardy_tests tests/hardy_tests.cpp)
    target_link_libraries(deathward_hardy_tests PRIVATE deathward_core)
    add_test(NAME hardy_family COMMAND deathward_hardy_tests)
    add_executable(deathward_rock_spider_tests tests/rock_spider_tests.cpp)
    target_link_libraries(deathward_rock_spider_tests PRIVATE deathward_core)
    add_test(NAME rock_spider_family COMMAND deathward_rock_spider_tests)
    add_executable(deathward_spider_variant_tests tests/spider_variant_tests.cpp)
    target_link_libraries(deathward_spider_variant_tests PRIVATE deathward_core)
    add_test(NAME spider_variants COMMAND deathward_spider_variant_tests)
    add_executable(deathward_long_legs_tests tests/long_legs_tests.cpp)
    target_link_libraries(deathward_long_legs_tests PRIVATE deathward_core)
    add_test(NAME long_legs_and_sack COMMAND deathward_long_legs_tests)
    add_executable(deathward_maw_family_tests tests/maw_family_tests.cpp)
    target_link_libraries(deathward_maw_family_tests PRIVATE deathward_core)
    add_test(NAME maw_family COMMAND deathward_maw_family_tests)
    add_executable(deathward_host_tests tests/host_tests.cpp)
    target_link_libraries(deathward_host_tests PRIVATE deathward_core)
    add_test(NAME hosts COMMAND deathward_host_tests)
    add_executable(deathward_hard_host_tests tests/hard_host_tests.cpp)
    target_link_libraries(deathward_hard_host_tests PRIVATE deathward_core)
    add_test(NAME hard_host COMMAND deathward_hard_host_tests)
    add_executable(deathward_mushroom_tests tests/mushroom_tests.cpp)
    target_link_libraries(deathward_mushroom_tests PRIVATE deathward_core)
    add_test(NAME mushroom COMMAND deathward_mushroom_tests)
    add_executable(deathward_trite_tests tests/trite_tests.cpp)
    target_link_libraries(deathward_trite_tests PRIVATE deathward_core)
    add_test(NAME trite COMMAND deathward_trite_tests)
    add_executable(deathward_eggy_tests tests/eggy_tests.cpp)
    target_link_libraries(deathward_eggy_tests PRIVATE deathward_core)
    add_test(NAME eggy COMMAND deathward_eggy_tests)
    add_executable(deathward_tainted_hopper_tests tests/tainted_hopper_tests.cpp)
    target_link_libraries(deathward_tainted_hopper_tests PRIVATE deathward_core)
    add_test(NAME tainted_hopper COMMAND deathward_tainted_hopper_tests)
    add_executable(deathward_adaptive_armor_tests tests/adaptive_armor_tests.cpp)
    target_link_libraries(deathward_adaptive_armor_tests PRIVATE deathward_core)
    add_test(NAME adaptive_armor COMMAND deathward_adaptive_armor_tests)
    add_executable(deathward_leaper_tests tests/leaper_tests.cpp)
    target_link_libraries(deathward_leaper_tests PRIVATE deathward_core)
    add_test(NAME leapers COMMAND deathward_leaper_tests)
    add_executable(deathward_boil_tests tests/boil_tests.cpp)
    target_link_libraries(deathward_boil_tests PRIVATE deathward_core)
    add_test(NAME boil_family COMMAND deathward_boil_tests)
    add_executable(deathward_mullighoul_tests tests/mullighoul_tests.cpp)
    target_link_libraries(deathward_mullighoul_tests PRIVATE deathward_core)
    add_test(NAME willo_and_mullighoul COMMAND deathward_mullighoul_tests)
    add_executable(deathward_prey_tests tests/prey_tests.cpp)
    target_link_libraries(deathward_prey_tests PRIVATE deathward_core)
    add_test(NAME prey_and_small_leech COMMAND deathward_prey_tests)
    add_executable(deathward_segmented_boss_tests tests/segmented_boss_tests.cpp)
    target_link_libraries(deathward_segmented_boss_tests PRIVATE deathward_core raylib)
    add_test(NAME segmented_bosses COMMAND deathward_segmented_boss_tests)
    add_executable(deathward_shell_tests tests/shell_tests.cpp)
    target_link_libraries(deathward_shell_tests PRIVATE deathward_core)
    add_test(NAME shell_boss COMMAND deathward_shell_tests)
    add_executable(deathward_theme_tests tests/theme_tests.cpp)
    target_link_libraries(deathward_theme_tests PRIVATE deathward_core)
    add_test(NAME mission_themes COMMAND deathward_theme_tests)
    add_executable(deathward_hub_tests tests/hub_tests.cpp)
    target_link_libraries(deathward_hub_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_hub_tests PRIVATE DEATHWARD_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_test(NAME imported_town_navigation COMMAND deathward_hub_tests)
    add_executable(deathward_tests tests/tests.cpp)
    target_link_libraries(deathward_tests PRIVATE deathward_core)
    add_test(NAME core_contracts COMMAND deathward_tests)
    # Step 1 only: standalone attribute contract, with no gameplay dependency.
    add_executable(deathward_player_attributes_tests tests/player_attributes_tests.cpp)
    target_include_directories(deathward_player_attributes_tests PRIVATE src)
    add_test(NAME player_attributes_contract COMMAND deathward_player_attributes_tests)
    add_executable(deathward_player_speed_tests tests/player_speed_tests.cpp)
    add_executable(deathward_balance_preset_tests tests/balance_preset_tests.cpp)
    target_link_libraries(deathward_balance_preset_tests PRIVATE deathward_core)
    add_test(NAME balance_preset_contract COMMAND deathward_balance_preset_tests)
    target_link_libraries(deathward_player_speed_tests PRIVATE deathward_core)
    add_test(NAME player_speed_attribute COMMAND deathward_player_speed_tests)
    add_executable(deathward_canonical_shooting_tests tests/canonical_shooting_integration_tests.cpp)
    target_link_libraries(deathward_canonical_shooting_tests PRIVATE deathward_core)
    add_test(NAME canonical_shooting_integration COMMAND deathward_canonical_shooting_tests)
    add_executable(deathward_spider_pooter_movement_tests tests/spider_pooter_movement_tests.cpp)
    target_link_libraries(deathward_spider_pooter_movement_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_spider_pooter_movement_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME spider_pooter_movement COMMAND deathward_spider_pooter_movement_tests)
    add_test(NAME spider_pooter_movement_30hz COMMAND deathward_spider_pooter_movement_tests --substeps 1)
    add_test(NAME spider_pooter_movement_120hz COMMAND deathward_spider_pooter_movement_tests --substeps 4)
    add_executable(deathward_red_heart_reward_reference_tests tests/red_heart_reward_reference_tests.cpp)
    target_include_directories(deathward_red_heart_reward_reference_tests PRIVATE src)
    target_compile_definitions(deathward_red_heart_reward_reference_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME red_heart_reward_reference COMMAND deathward_red_heart_reward_reference_tests)
    add_executable(deathward_red_heart_timing_reference_tests tests/red_heart_timing_reference_tests.cpp)
    target_include_directories(deathward_red_heart_timing_reference_tests PRIVATE src)
    target_compile_definitions(deathward_red_heart_timing_reference_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME red_heart_timing_reference COMMAND deathward_red_heart_timing_reference_tests)
    add_executable(deathward_source_floor_tests tests/source_floor_contents_tests.cpp)
    target_link_libraries(deathward_source_floor_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_source_floor_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME complete_source_floor_contents COMMAND deathward_source_floor_tests)
    add_executable(deathward_room_heart_tests tests/room_heart_tests.cpp)
    target_link_libraries(deathward_room_heart_tests PRIVATE deathward_core)
    add_test(NAME room_heart_layouts COMMAND deathward_room_heart_tests)
    add_executable(deathward_heart_rock_room_tests tests/heart_rock_room_tests.cpp)
    target_link_libraries(deathward_heart_rock_room_tests PRIVATE deathward_core)
    add_test(NAME heart_rock_room COMMAND deathward_heart_rock_room_tests)
    add_executable(deathward_combat_rock_room_tests tests/combat_rock_room_tests.cpp)
    target_link_libraries(deathward_combat_rock_room_tests PRIVATE deathward_core)
    add_test(NAME combat_rock_room COMMAND deathward_combat_rock_room_tests)
    add_executable(deathward_room_coverage_tests tests/room_coverage_tests.cpp)
    target_link_libraries(deathward_room_coverage_tests PRIVATE deathward_core)
    add_test(NAME source_room_coverage COMMAND deathward_room_coverage_tests)
    add_executable(deathward_chest_tests tests/chest_tests.cpp)
    target_link_libraries(deathward_chest_tests PRIVATE deathward_core)
    add_test(NAME chest_gameplay COMMAND deathward_chest_tests)
    add_executable(deathward_chest_layout_tests tests/chest_layout_tests.cpp)
    target_link_libraries(deathward_chest_layout_tests PRIVATE deathward_core)
    add_test(NAME preplaced_chest_layout COMMAND deathward_chest_layout_tests)
    add_executable(deathward_key_reward_tests tests/key_reward_tests.cpp)
    target_link_libraries(deathward_key_reward_tests PRIVATE deathward_core)
    add_test(NAME ordinary_key_gameplay COMMAND deathward_key_reward_tests)
    add_executable(deathward_key_layout_tests tests/key_layout_tests.cpp)
    target_link_libraries(deathward_key_layout_tests PRIVATE deathward_core)
    add_test(NAME preplaced_key_layout COMMAND deathward_key_layout_tests)
    add_executable(deathward_bomb_reward_tests tests/bomb_reward_tests.cpp)
    target_link_libraries(deathward_bomb_reward_tests PRIVATE deathward_core)
    add_test(NAME ordinary_bomb_gameplay COMMAND deathward_bomb_reward_tests)
    add_executable(deathward_bomb_layout_tests tests/bomb_layout_tests.cpp)
    target_link_libraries(deathward_bomb_layout_tests PRIVATE deathward_core)
    add_test(NAME preplaced_bomb_layout COMMAND deathward_bomb_layout_tests)

    add_executable(deathward_coin_layout_tests tests/coin_layout_tests.cpp)
    target_link_libraries(deathward_coin_layout_tests PRIVATE deathward_core)
    add_test(NAME preplaced_coin_layout COMMAND deathward_coin_layout_tests)
    add_executable(deathward_coin_reward_tests tests/coin_reward_tests.cpp)
    target_link_libraries(deathward_coin_reward_tests PRIVATE deathward_core)
    add_test(NAME coin_reward_gameplay COMMAND deathward_coin_reward_tests)
    add_executable(deathward_four_gaper_room_tests tests/four_gaper_room_tests.cpp)
    target_link_libraries(deathward_four_gaper_room_tests PRIVATE deathward_core)
    add_test(NAME four_gaper_room COMMAND deathward_four_gaper_room_tests)
    add_executable(deathward_source_room_selection_tests tests/source_room_selection_tests.cpp)
    target_include_directories(deathward_source_room_selection_tests PRIVATE src)
    target_compile_definitions(deathward_source_room_selection_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME source_room_selection_reference COMMAND deathward_source_room_selection_tests)
    add_executable(deathward_red_heart_reward_tests tests/red_heart_reward_tests.cpp)
    target_link_libraries(deathward_red_heart_reward_tests PRIVATE deathward_core)
    add_test(NAME red_heart_reward_gameplay COMMAND deathward_red_heart_reward_tests)
    add_executable(deathward_source_combat_room_tests tests/source_combat_room_tests.cpp)
    target_link_libraries(deathward_source_combat_room_tests PRIVATE deathward_core)
    add_test(NAME source_combat_room COMMAND deathward_source_combat_room_tests)
    add_executable(deathward_combat_balance_gameplay_tests tests/combat_balance_gameplay_tests.cpp)
    target_link_libraries(deathward_combat_balance_gameplay_tests PRIVATE deathward_core)
    add_test(NAME combat_balance_gameplay COMMAND deathward_combat_balance_gameplay_tests)
    add_executable(deathward_gaper_gameplay_tests tests/gaper_gameplay_tests.cpp)
    target_link_libraries(deathward_gaper_gameplay_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_gaper_gameplay_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME gaper_gameplay COMMAND deathward_gaper_gameplay_tests)
    add_executable(deathward_spider_gameplay_tests tests/spider_gameplay_tests.cpp)
    target_link_libraries(deathward_spider_gameplay_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_spider_gameplay_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME spider_gameplay COMMAND deathward_spider_gameplay_tests)
    add_executable(deathward_pooter_gameplay_tests tests/pooter_gameplay_tests.cpp)
    target_link_libraries(deathward_pooter_gameplay_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_pooter_gameplay_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME pooter_gameplay COMMAND deathward_pooter_gameplay_tests)
    add_executable(deathward_gaper_trajectory_tests tests/gaper_trajectory_tests.cpp)
    target_link_libraries(deathward_gaper_trajectory_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_gaper_trajectory_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME gaper_trajectories COMMAND deathward_gaper_trajectory_tests)
    add_test(NAME gaper_trajectories_substeps COMMAND deathward_gaper_trajectory_tests --substeps 2)
    add_executable(deathward_source_room_review_tests tests/source_room_review_tests.cpp)
    target_link_libraries(deathward_source_room_review_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_source_room_review_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME source_room_review COMMAND deathward_source_room_review_tests)
    add_executable(deathward_native_player_adapter_tests tests/native_player_adapter_tests.cpp)
    target_link_libraries(deathward_native_player_adapter_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_native_player_adapter_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME native_player_adapter COMMAND deathward_native_player_adapter_tests)
    add_executable(deathward_native_motion_reference_tests tests/native_motion_reference_tests.cpp)
    target_link_libraries(deathward_native_motion_reference_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_native_motion_reference_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME native_motion_reference COMMAND deathward_native_motion_reference_tests)
    add_executable(deathward_enemy_movement_calibration_tests tests/enemy_movement_calibration_tests.cpp)
    target_link_libraries(deathward_enemy_movement_calibration_tests PRIVATE deathward_core)
    add_test(NAME enemy_movement_calibration COMMAND deathward_enemy_movement_calibration_tests)
    add_executable(deathward_damage_health_tests tests/damage_health_calibration_tests.cpp)
    target_link_libraries(deathward_damage_health_tests PRIVATE deathward_core)
    add_test(NAME damage_health_calibration COMMAND deathward_damage_health_tests)
    add_executable(deathward_enemy_tests tests/enemy_tests.cpp)
    target_link_libraries(deathward_enemy_tests PRIVATE deathward_core)
    add_test(NAME enemy_behaviors COMMAND deathward_enemy_tests)
    add_executable(deathward_dungeon_tests tests/dungeon_tests.cpp)
    target_link_libraries(deathward_dungeon_tests PRIVATE deathward_core)
    add_test(NAME generated_dungeons COMMAND deathward_dungeon_tests)
    add_executable(deathward_room_graph_tests tests/room_graph_tests.cpp)
    target_link_libraries(deathward_room_graph_tests PRIVATE deathward_core)
    add_test(NAME generated_room_graphs COMMAND deathward_room_graph_tests)
    # Run explicitly when a graphics display is available; keep CTest headless.
    add_executable(deathward_occlusion_tests tests/occlusion_tests.cpp src/render/PostProcess.cpp src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/TownScene.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp)
    target_link_libraries(deathward_occlusion_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_occlusion_tests)
    add_executable(deathward_post_process_tests tests/post_process_tests.cpp src/render/PostProcess.cpp)
    target_include_directories(deathward_post_process_tests PRIVATE src)
    target_link_libraries(deathward_post_process_tests PRIVATE deathward_core raylib)
    add_executable(deathward_editor_tests tests/editor_tests.cpp src/render/AnimalModels.cpp src/render/PostProcess.cpp src/editor/TownEditor.cpp src/editor/TownEditorAnimals.cpp src/editor/TownEditorNavigation.cpp src/render/TownScene.cpp)
    target_link_libraries(deathward_editor_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_editor_tests)
    add_executable(deathward_input_tests tests/input_tests.cpp src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp src/render/TownScene.cpp)
    target_link_libraries(deathward_input_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_input_tests)
    add_executable(deathward_gds_tests tests/gds_tests.cpp src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp src/render/TownScene.cpp)
    target_link_libraries(deathward_gds_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_gds_tests)
    add_test(NAME canyon_junction COMMAND deathward_gds_tests --canyon-junction)
    add_test(NAME canyon_crossing COMMAND deathward_gds_tests --canyon-crossing)
    add_test(NAME canyon_encounter COMMAND deathward_gds_tests --canyon-encounter)
    add_test(NAME combat_effects COMMAND deathward_gds_tests --combat-effects)
    add_test(NAME canyon_canoe_game COMMAND deathward_gds_tests --canoe)
    add_test(NAME canyon_camera COMMAND deathward_gds_tests --canyon-camera)
    add_test(NAME hub_palette COMMAND deathward_gds_tests --hub-palette)
    add_test(NAME hub_expedition COMMAND deathward_gds_tests --hub-expedition)
    add_test(NAME canyon_soil COMMAND deathward_gds_tests --canyon-soil)
    add_test(NAME canyon_dust COMMAND deathward_gds_tests --canyon-dust)
    add_test(NAME canyon_camp COMMAND deathward_gds_tests --canyon-camp)
    add_test(NAME canyon_barricades COMMAND deathward_gds_tests --barricades)
    add_test(NAME canyon_autoplay COMMAND deathward_gds_tests --autoplay)
    if(NOT EMSCRIPTEN)
        add_test(NAME canyon_autoplay_route COMMAND deathward_gds_tests --autoplay-route)
        add_test(NAME canyon_autoplay_economy COMMAND deathward_gds_tests --autoplay-economy)
        add_test(NAME canyon_autoplay_profiles COMMAND deathward_gds_tests --autoplay-profiles)
        add_test(NAME canyon_autoplay_abilities COMMAND deathward_gds_tests --autoplay-abilities)
        if(Python3_Interpreter_FOUND)
            add_test(NAME canyon_autoplay_experiment COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/autoplay_experiment.py"
                "$<TARGET_FILE:deathward>" "${CMAKE_CURRENT_BINARY_DIR}/Testing/autoplay")
            add_test(NAME canyon_autoplay_floors COMMAND ${Python3_EXECUTABLE}
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/autoplay_floors.py"
                "$<TARGET_FILE:deathward>" "${CMAKE_CURRENT_BINARY_DIR}/Testing/autoplay")
            set_tests_properties(canyon_autoplay_experiment canyon_autoplay_floors PROPERTIES
                ENVIRONMENT "DISPLAY=;WAYLAND_DISPLAY=;PULSE_SERVER=invalid")
        endif()
        add_test(NAME canyon_autoplay_headless COMMAND deathward --headless --seed 72 --cpu-percent 100
            --output "${CMAKE_CURRENT_BINARY_DIR}/Testing/autoplay")
        set_tests_properties(canyon_autoplay_headless PROPERTIES
            PASS_REGULAR_EXPRESSION "Seed 72 encounter 1 room 3 .*Encounter cleared"
            ENVIRONMENT "DISPLAY=;WAYLAND_DISPLAY=;PULSE_SERVER=invalid")
        add_test(NAME canyon_autoplay_floor COMMAND deathward --headless --autoplay-floor --seed 7 --cpu-percent 100
            --output "${CMAKE_CURRENT_BINARY_DIR}/Testing/autoplay")
        set_tests_properties(canyon_autoplay_floor PROPERTIES
            PASS_REGULAR_EXPRESSION "Seed 7 floor 1 .*Floor completed"
            ENVIRONMENT "DISPLAY=;WAYLAND_DISPLAY=;PULSE_SERVER=invalid")
    endif()
    add_test(NAME canyon_actors COMMAND deathward_gds_tests --canyon-actors)
    add_test(NAME canyon_visibility COMMAND deathward_gds_tests --canyon-visibility)
    add_test(NAME canyon_firelight COMMAND deathward_gds_tests --canyon-firelight)
    add_test(NAME canyon_mines COMMAND deathward_gds_tests --canyon-mines)
    add_test(NAME canyon_expedition COMMAND deathward_gds_tests --canyon-expedition)
    add_test(NAME canyon_completion COMMAND deathward_gds_tests --canyon-completion)
    add_test(NAME canyon_rail_completion COMMAND deathward_gds_tests --canyon-completion 10)
    add_test(NAME canyon_rail_clearance COMMAND deathward_gds_tests --canyon-rails)
    add_test(NAME canyon_orbit_completion COMMAND deathward_gds_tests --canyon-completion 5)
    # These expeditions enter two late fights with only one or two half-hearts.
    # Record real inputs, then replay without using the combat planner.
    add_test(NAME canyon_six_floor_replay COMMAND deathward_gds_tests --canyon-completion 2)
    add_test(NAME canyon_eight_floor_replay COMMAND deathward_gds_tests --canyon-completion 15)
    add_executable(deathward_plateau_tests tests/plateau_tests.cpp)
    target_link_libraries(deathward_plateau_tests PRIVATE deathward_core)
    deathward_assets(deathward_plateau_tests)
    add_test(NAME canyon_plateaus COMMAND deathward_plateau_tests)
    add_test(NAME canyon_plateau_bridges COMMAND deathward_plateau_tests designs)
    add_test(NAME canyon_plateaus_disabled COMMAND deathward_plateau_tests disabled 9 9)
    add_executable(deathward_canyon_travel_tests tests/canyon_travel_tests.cpp src/render/GroundSurface.cpp)
    target_link_libraries(deathward_canyon_travel_tests PRIVATE deathward_core)
    deathward_assets(deathward_canyon_travel_tests)
    add_test(NAME canyon_travel COMMAND deathward_canyon_travel_tests)
    add_test(NAME canyon_fire_walk COMMAND deathward_canyon_travel_tests --fires)
    add_test(NAME canyon_canoes COMMAND deathward_canyon_travel_tests --canoes)
    add_test(NAME canyon_abandoned_settlement COMMAND deathward_gds_tests --abandoned-settlement)
    add_test(NAME canyon_room_relief COMMAND deathward_gds_tests --room-relief)
    add_test(NAME canyon_breakable_cover COMMAND deathward_gds_tests --breakable-cover)
    add_test(NAME canyon_wind_plateau COMMAND deathward_gds_tests --wind-plateau)
    add_test(NAME canyon_ancient_ruins COMMAND deathward_gds_tests --ancient-ruins)
    add_test(NAME canyon_eroded_sandstone COMMAND deathward_gds_tests --eroded-sandstone)
    add_test(NAME canyon_desert_oasis COMMAND deathward_gds_tests --desert-oasis)
    add_test(NAME canyon_collapse COMMAND deathward_gds_tests --collapsed-canyon)
    add_test(NAME canyon_dry_basin COMMAND deathward_gds_tests --canyon-dry-basin)
    add_test(NAME canyon_cactus_valley COMMAND deathward_gds_tests --canyon-cactus-valley)
    add_test(NAME canyon_vista_shadows COMMAND deathward_gds_tests --canyon-vista-shadows)
    add_test(NAME canyon_open_vistas COMMAND deathward_canyon_travel_tests --vistas)
    add_test(NAME canyon_wagon_tracks COMMAND deathward_canyon_travel_tests --wagon-tracks)
    add_test(NAME canyon_ford COMMAND deathward_canyon_travel_tests --ford)
    add_test(NAME canyon_river_seams COMMAND deathward_canyon_travel_tests --river-seams)
    add_test(NAME canyon_river_coverage COMMAND deathward_canyon_travel_tests --river-coverage)
    add_test(NAME canyon_river_atlas COMMAND deathward_canyon_travel_tests --river-atlas)
    # A boundary bend over the west stair and a near-tangent shore turn
    # on the approach to a locked room. Both require real movement.
    add_test(NAME canyon_river_stair COMMAND deathward_canyon_travel_tests --walk 18 75 10)
    add_test(NAME canyon_river_turn COMMAND deathward_canyon_travel_tests --walk 273 110 14 18)
    add_test(NAME canyon_river_key COMMAND deathward_canyon_travel_tests --walk 123 75 10)
    add_test(NAME canyon_river_map COMMAND deathward_gds_tests --canyon-ford)
    add_test(NAME canyon_atlas COMMAND deathward_gds_tests --canyon-atlas)
    add_test(NAME canyon_route_preview COMMAND deathward_gds_tests --canyon-routes)
    add_test(NAME canyon_route_perimeter COMMAND deathward_gds_tests --canyon-routes --perimeter)
    add_test(NAME canyon_route_trip COMMAND deathward_gds_tests --canyon-travel-review)
    add_test(NAME canyon_floor COMMAND deathward_gds_tests --canyon-floor)
    add_test(NAME canyon_temple_pass COMMAND deathward_gds_tests --temple-pass)
    add_test(NAME canyon_elevated_size COMMAND deathward_gds_tests --elevated-size)
    add_test(NAME canyon_floor_sweep COMMAND deathward_gds_tests --canyon-floor-sweep)
    # The geometry regression runs locally. Only the optional reference script needs the donor checkout.
    add_executable(canyon_formation_samples tests/canyon_formation_samples.cpp)
    target_include_directories(canyon_formation_samples PRIVATE src)
    target_link_libraries(canyon_formation_samples PRIVATE raylib)
    add_test(NAME canyon_resize COMMAND canyon_formation_samples --resize)
    add_executable(deathward_pose_cache_tests tests/pose_cache_tests.cpp src/render/PostProcess.cpp src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/Renderer.cpp src/render/CanyonMap.cpp src/render/PlayerModel.cpp src/render/AnimalModels.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp src/render/TownScene.cpp)
    target_link_libraries(deathward_pose_cache_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_pose_cache_tests)
    add_executable(deathward_trailer_tests tests/trailer_player_tests.cpp)
    target_include_directories(deathward_trailer_tests PRIVATE src)
    target_link_libraries(deathward_trailer_tests PRIVATE deathward_video raylib)
    deathward_assets(deathward_trailer_tests)
    # Like deathward_input_tests, run explicitly on a graphics-capable desktop.
    add_executable(deathward_player_model_tests tests/player_model_tests.cpp src/render/PlayerModel.cpp)
    target_link_libraries(deathward_player_model_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_player_model_tests)
    add_executable(deathward_town_assets_tests tests/town_assets_tests.cpp src/render/TownScene.cpp)
    target_link_libraries(deathward_town_assets_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_town_assets_tests)
    add_executable(deathward_mission_lighting_tests tests/mission_lighting_tests.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp)
    target_link_libraries(deathward_mission_lighting_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_mission_lighting_tests)
    add_executable(deathward_western_assets_tests tests/western_assets_tests.cpp src/render/WesternScene.cpp src/render/CanyonScene.cpp)
    target_link_libraries(deathward_western_assets_tests PRIVATE deathward_core raylib)
    deathward_assets(deathward_western_assets_tests)
endif()

if(BUILD_TESTING)
    add_executable(deathward_mixed_fly_room_tests tests/mixed_fly_room_tests.cpp)
    target_link_libraries(deathward_mixed_fly_room_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_mixed_fly_room_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME mixed_fly_room_delivery COMMAND deathward_mixed_fly_room_tests)
    add_test(NAME mixed_fly_room_user_size COMMAND deathward_mixed_fly_room_tests --room 11 1.1 7 9)
    add_test(NAME mixed_fly_room_medium_size COMMAND deathward_mixed_fly_room_tests --room 31 1.2 8 9)
    add_test(NAME mixed_fly_room_large_size COMMAND deathward_mixed_fly_room_tests --room 1 1.5 10 10)
    add_executable(deathward_recorded_duke_room_tests tests/recorded_duke_room_tests.cpp)
    target_link_libraries(deathward_recorded_duke_room_tests PRIVATE deathward_core)
    add_test(NAME recorded_duke_room_delivery COMMAND deathward_recorded_duke_room_tests)
add_executable(deathward_shopkeeper_tests tests/shopkeeper_tests.cpp)
target_link_libraries(deathward_shopkeeper_tests PRIVATE deathward_core)
target_compile_definitions(deathward_shopkeeper_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME shopkeeper_delivery COMMAND deathward_shopkeeper_tests)
    add_executable(deathward_yellow_plate_tests tests/yellow_plate_tests.cpp)
    target_link_libraries(deathward_yellow_plate_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_yellow_plate_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME yellow_plate_delivery COMMAND deathward_yellow_plate_tests)
    add_executable(deathward_sacrifice_destructibles_tests tests/sacrifice_destructibles_tests.cpp)
    target_link_libraries(deathward_sacrifice_destructibles_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_sacrifice_destructibles_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME sacrifice_destructibles_delivery COMMAND deathward_sacrifice_destructibles_tests)
    add_executable(deathward_sacrifice_tests tests/sacrifice_tests.cpp)
    target_link_libraries(deathward_sacrifice_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_sacrifice_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME sacrifice_spikes_delivery COMMAND deathward_sacrifice_tests)

    add_executable(deathward_beggar_explosion_tests tests/beggar_explosion_tests.cpp)
    target_link_libraries(deathward_beggar_explosion_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_beggar_explosion_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME beggar_explosion_delivery COMMAND deathward_beggar_explosion_tests)

    add_executable(deathward_coin_beggar_tests tests/coin_beggar_tests.cpp)
    target_link_libraries(deathward_coin_beggar_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_coin_beggar_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME coin_beggar_delivery COMMAND deathward_coin_beggar_tests)

    add_executable(deathward_super_secret_tests tests/super_secret_tests.cpp)
    target_link_libraries(deathward_super_secret_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_super_secret_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME super_secret_delivery COMMAND deathward_super_secret_tests)
    add_executable(deathward_secret_contents_tests tests/secret_contents_tests.cpp)
    target_link_libraries(deathward_secret_contents_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_secret_contents_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME secret_contents_delivery COMMAND deathward_secret_contents_tests)
    add_executable(deathward_secret_access_tests tests/secret_access_tests.cpp)
    target_link_libraries(deathward_secret_access_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_secret_access_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME secret_access_delivery COMMAND deathward_secret_access_tests)
    add_executable(deathward_latch_key_tests tests/latch_key_tests.cpp)
    target_link_libraries(deathward_latch_key_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_latch_key_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME latch_key_delivery COMMAND deathward_latch_key_tests)
    add_executable(deathward_squeezy_tests tests/squeezy_tests.cpp)
    target_link_libraries(deathward_squeezy_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_squeezy_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME squeezy_delivery COMMAND deathward_squeezy_tests)
    add_executable(deathward_chest_pool_history_tests tests/chest_pool_history_tests.cpp)
    target_link_libraries(deathward_chest_pool_history_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_chest_pool_history_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME chest_pool_history_delivery COMMAND deathward_chest_pool_history_tests)
    add_executable(deathward_wire_coat_hanger_tests tests/wire_coat_hanger_tests.cpp)
    target_link_libraries(deathward_wire_coat_hanger_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_wire_coat_hanger_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME wire_coat_hanger_delivery COMMAND deathward_wire_coat_hanger_tests)
    add_executable(deathward_wooden_chest_loot_tests tests/wooden_chest_loot_tests.cpp)
    target_link_libraries(deathward_wooden_chest_loot_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_wooden_chest_loot_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME wooden_chest_loot_delivery COMMAND deathward_wooden_chest_loot_tests)
    add_executable(deathward_golden_chest_tests tests/golden_chest_tests.cpp)
    target_link_libraries(deathward_golden_chest_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_golden_chest_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME golden_chest_delivery COMMAND deathward_golden_chest_tests)
    add_executable(deathward_golden_key_tests tests/golden_key_tests.cpp)
    target_link_libraries(deathward_golden_key_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_golden_key_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME golden_key_delivery COMMAND deathward_golden_key_tests)
    add_executable(deathward_bag_bomb_tests tests/bag_bomb_tests.cpp)
    target_link_libraries(deathward_bag_bomb_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_bag_bomb_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME bag_bomb_delivery COMMAND deathward_bag_bomb_tests)
    add_executable(deathward_shop_grab_bag_tests tests/shop_grab_bag_tests.cpp)
    target_link_libraries(deathward_shop_grab_bag_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_shop_grab_bag_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME shop_grab_bag_delivery COMMAND deathward_shop_grab_bag_tests)
    add_executable(deathward_shop_battery_tests tests/shop_battery_tests.cpp)
    target_link_libraries(deathward_shop_battery_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_shop_battery_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME shop_battery_delivery COMMAND deathward_shop_battery_tests)
    add_executable(deathward_donation_milestone_tests tests/donation_milestone_tests.cpp)
    target_link_libraries(deathward_donation_milestone_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_donation_milestone_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME donation_milestone_delivery COMMAND deathward_donation_milestone_tests)
    add_executable(deathward_coin_donation_tests tests/coin_donation_tests.cpp)
    target_link_libraries(deathward_coin_donation_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_coin_donation_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME coin_donation_delivery COMMAND deathward_coin_donation_tests)
    add_executable(deathward_blood_machine_explosion_tests tests/blood_machine_explosion_tests.cpp)
    target_link_libraries(deathward_blood_machine_explosion_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_blood_machine_explosion_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME blood_machine_explosion_delivery COMMAND deathward_blood_machine_explosion_tests)
    add_executable(deathward_recorded_shop_tests tests/recorded_shop_tests.cpp)
    target_link_libraries(deathward_recorded_shop_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_recorded_shop_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME recorded_shop_delivery COMMAND deathward_recorded_shop_tests)

    add_executable(deathward_temperance_tests tests/temperance_tests.cpp)
    target_link_libraries(deathward_temperance_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_temperance_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME temperance_delivery COMMAND deathward_temperance_tests 6)

    add_executable(deathward_coin_purse_tests tests/coin_purse_tests.cpp)
    target_link_libraries(deathward_coin_purse_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_coin_purse_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME coin_purse_pill_delivery COMMAND deathward_coin_purse_tests 2)
    add_executable(deathward_moms_eye_tests tests/moms_eye_tests.cpp)
    target_link_libraries(deathward_moms_eye_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_moms_eye_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME moms_eye_treasure_delivery COMMAND deathward_moms_eye_tests)
    add_executable(deathward_frowning_room_tests tests/frowning_room_tests.cpp)
    target_link_libraries(deathward_frowning_room_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_frowning_room_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME frowning_room_delivery COMMAND deathward_frowning_room_tests 456 1205)
    add_executable(deathward_round_worm_tests tests/round_worm_tests.cpp)
    target_link_libraries(deathward_round_worm_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_round_worm_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME round_worm_delivery COMMAND deathward_round_worm_tests)
    add_executable(deathward_full_fly_tests tests/full_fly_tests.cpp)
    target_link_libraries(deathward_full_fly_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_full_fly_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME full_fly_delivery COMMAND deathward_full_fly_tests)
    add_executable(deathward_room_props_tests tests/room_props_tests.cpp)
    target_link_libraries(deathward_room_props_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_room_props_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME ordinary_room_props COMMAND deathward_room_props_tests)
    add_executable(deathward_screw_reward_tests tests/screw_reward_tests.cpp)
    target_link_libraries(deathward_screw_reward_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_screw_reward_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME screw_boss_reward COMMAND deathward_screw_reward_tests)
    add_executable(deathward_seeded_boss_tests tests/seeded_boss_tests.cpp)
    target_link_libraries(deathward_seeded_boss_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_seeded_boss_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME seeded_opening_bosses COMMAND deathward_seeded_boss_tests)
    add_executable(deathward_duke_loop_tests tests/duke_loop_tests.cpp)
    target_link_libraries(deathward_duke_loop_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_duke_loop_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME duke_boss_loop COMMAND deathward_duke_loop_tests)
    add_executable(deathward_monstro_loop_tests tests/monstro_loop_tests.cpp)
    target_link_libraries(deathward_monstro_loop_tests PRIVATE deathward_core)
    target_compile_definitions(deathward_monstro_loop_tests PRIVATE DEATHWARD_TEST_ROOT="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME monstro_boss_loop COMMAND deathward_monstro_loop_tests)
endif()

if(BUILD_TESTING AND NOT EMSCRIPTEN)
    add_executable(deathward_override_tests EXCLUDE_FROM_ALL tests/override_tests.cpp
        src/core/Game.cpp src/core/GameTuning.cpp src/core/GameQuest.cpp src/render/TownScene.cpp src/render/AnimalModels.cpp)
    target_link_libraries(deathward_override_tests PRIVATE deathward_core raylib nlohmann_json::nlohmann_json)
    deathward_assets(deathward_override_tests)
    add_test(NAME development_overrides COMMAND deathward_override_tests)
endif()
