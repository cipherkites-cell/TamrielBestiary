// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>

#include <d3d11.h>
#include <dxgi.h>
#include <wincodec.h>
#include <windows.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>

#include <nlohmann/json.hpp>
#include <spdlog/sinks/basic_file_sink.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std::literals;

namespace TamrielBestiary
{
    inline constexpr std::uint32_t kCosaveUniqueID    = 'TMBT';
    inline constexpr std::uint32_t kCosaveStateRecord = 'BST1';
    inline constexpr std::uint32_t kCosaveVersion     = 1;

    // 100% Binary-verified directly against Skyrim.esm, Dawnguard.esm, and Dragonborn.esm
    namespace FormIDs
    {
        // ActorType Keywords (Skyrim.esm KYWD)
        inline constexpr RE::FormID kKwDragon          = 0x00035D59;
        inline constexpr RE::FormID kKwUndead          = 0x00013796;
        inline constexpr RE::FormID kKwDaedra          = 0x00013797;
        inline constexpr RE::FormID kKwAnimal          = 0x00013798;
        inline constexpr RE::FormID kKwCreature        = 0x00013795;
        inline constexpr RE::FormID kKwDwarven         = 0x0001397A;
        inline constexpr RE::FormID kKwGhost           = 0x000D205E;
        inline constexpr RE::FormID kKwTroll           = 0x000F5D16;
        inline constexpr RE::FormID kKwNPC             = 0x00013794;

        // Vanilla Creature Races (Skyrim.esm RACE)
        inline constexpr RE::FormID kRaceDragon             = 0x00012E82;
        inline constexpr RE::FormID kRaceAlduin             = 0x000E7713;
        inline constexpr RE::FormID kRaceUndeadDragon       = 0x001052A3;
        inline constexpr RE::FormID kRaceDraugr             = 0x00000D53;
        inline constexpr RE::FormID kRaceDraugrMagic        = 0x000F71DC;
        inline constexpr RE::FormID kRaceSkeleton           = 0x000B7998;
        inline constexpr RE::FormID kRaceDragonPriest       = 0x000131EF;
        inline constexpr RE::FormID kRaceWolf               = 0x0001320A;
        inline constexpr RE::FormID kRaceBearBrown          = 0x000131E7;
        inline constexpr RE::FormID kRaceBearBlack          = 0x000131E8;
        inline constexpr RE::FormID kRaceBearSnow           = 0x000131E9;
        inline constexpr RE::FormID kRaceSabreCat           = 0x00013200;
        inline constexpr RE::FormID kRaceSabreCatSnowy      = 0x00013202;
        inline constexpr RE::FormID kRaceTroll              = 0x00013205;
        inline constexpr RE::FormID kRaceTrollFrost         = 0x00013206;
        inline constexpr RE::FormID kRaceGiant              = 0x000131F9;
        inline constexpr RE::FormID kRaceMammoth            = 0x000131FF;
        inline constexpr RE::FormID kRaceSpider             = 0x000131F8;
        inline constexpr RE::FormID kRaceSpiderLarge        = 0x00053477;
        inline constexpr RE::FormID kRaceSpiderGiant        = 0x0004E507;
        inline constexpr RE::FormID kRaceChaurus            = 0x000131EB;
        inline constexpr RE::FormID kRaceChaurusReaper      = 0x000A5601;
        inline constexpr RE::FormID kRaceMudcrab            = 0x000BA545;
        inline constexpr RE::FormID kRaceHorker             = 0x000131FC;
        inline constexpr RE::FormID kRaceSkeever            = 0x00013201;
        inline constexpr RE::FormID kRaceSlaughterfish      = 0x00013203;
        inline constexpr RE::FormID kRaceDwemerSpider       = 0x000131F3;
        inline constexpr RE::FormID kRaceDwemerSphere       = 0x000131F2;
        inline constexpr RE::FormID kRaceDwemerCenturion    = 0x000131F1;
        inline constexpr RE::FormID kRaceAtronachFlame      = 0x000131F5;
        inline constexpr RE::FormID kRaceAtronachFrost      = 0x000131F6;
        inline constexpr RE::FormID kRaceAtronachStorm      = 0x000131F7;
        inline constexpr RE::FormID kRaceDremora            = 0x000131F0;
        inline constexpr RE::FormID kRaceSpriggan           = 0x00013204;
        inline constexpr RE::FormID kRaceSprigganMatron     = 0x000F3903;
        inline constexpr RE::FormID kRaceHagraven           = 0x000131FB;
        inline constexpr RE::FormID kRaceWisp               = 0x00013208;
        inline constexpr RE::FormID kRaceWitchlight         = 0x00013209;
        inline constexpr RE::FormID kRaceIceWraith          = 0x000131FE;
        inline constexpr RE::FormID kRaceFalmer             = 0x000131F4;
        inline constexpr RE::FormID kRaceWerewolf           = 0x000CDD84;

        // Vampire Faction (to classify humanoid Vampires cleanly!)
        inline constexpr RE::FormID kFacVampire             = 0x00027242;

        // DLC Local Race FormIDs (soft-resolved via TESDataHandler)
        inline constexpr RE::FormID kDLC1GargoyleLocal      = 0x00A2C6;  // Dawnguard.esm
        inline constexpr RE::FormID kDLC1VampLordLocal      = 0x00283A;  // Dawnguard.esm
        inline constexpr RE::FormID kDLC1ChaurusHuntLocal   = 0x0051FB;  // Dawnguard.esm
        inline constexpr RE::FormID kDLC1DeathHoundLocal    = 0x00C5F0;  // Dawnguard.esm

        inline constexpr RE::FormID kDLC2AshSpawnLocal      = 0x01B637;  // Dragonborn.esm
        inline constexpr RE::FormID kDLC2SeekerLocal        = 0x01DCB9;  // Dragonborn.esm
        inline constexpr RE::FormID kDLC2RieklingLocal      = 0x017F44;  // Dragonborn.esm
        inline constexpr RE::FormID kDLC2NetchLocal         = 0x01FEB8;  // Dragonborn.esm
        inline constexpr RE::FormID kDLC2WerebearLocal      = 0x01E17B;  // Dragonborn.esm
    }
}
