// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

namespace TamrielBestiary
{
    enum class BestiaryPreset : std::uint8_t
    {
        WitcherHunter   = 0,  // Balanced discovery, Live Target HUD, Hunter's Edge mastery bonuses
        ScholarCodex    = 1,  // Pure Encyclopedia (Zero stat buffs — ideal for Requiem / stat-purists)
        GrandHunter     = 2   // Faster mastery tiers + generous Hunter's Edge combat scaling
    };

    struct Config
    {
        bool          enabled                 = true;
        std::string   language                = "zh_CN";
        std::uint32_t toggleKeyVK             = VK_F1;   // Single comfortable key — ZERO Shift/Ctrl/Alt combos!
        bool          pauseGameWhenOpen       = true;
        float         uiScale                 = 1.00f;
        bool          enableNotifications     = true;

        // Live Combat Target HUD Card (Zero keypress required in combat!)
        bool          showTargetHudCard       = true;    // Compact live weakness card when aiming at / fighting studied foes
        int           targetHudCorner         = 0;       // 0=Top-Right, 1=Top-Left, 2=Bottom-Right
        bool          showHudForUnstudied     = true;    // Show "Unstudied Threat" card before first kill (hides stats until studied)

        // Discovery & Mastery Tuning
        bool          fogOfWarMode            = true;    // Undiscovered monsters show as mysterious "???" until encountered/slain
        bool          autoCatalogModded       = true;    // Automatically create Bestiary entries for custom modded monsters!
        bool          enableHuntersEdge       = true;    // Mastery Tiers I-IV grant tactical combat bonuses vs studied species
        float         huntersEdgeStrength     = 1.00f;   // 0.25x .. 2.00x scalar for Hunter's Edge bonuses
        float         masteryKillScale        = 1.00f;   // 0.50x .. 2.00x kill count required for Tiers II/III/IV

        static Config& GetSingleton() noexcept;
        static std::filesystem::path GetConfigPath();

        void ApplyPreset(BestiaryPreset a_preset);
        void Load();
        void Save() const;

        [[nodiscard]] static std::string VirtualKeyToLabel(std::uint32_t a_vk);
        [[nodiscard]] static std::uint32_t VirtualKeyToDXScanCode(std::uint32_t a_vk);
        [[nodiscard]] static std::uint32_t DXScanCodeToVirtualKey(std::uint32_t a_scanCode);
    };
}
