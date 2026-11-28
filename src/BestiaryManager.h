// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

#include "BestiaryData.h"

namespace TamrielBestiary
{
    class BestiaryManager
    {
    public:
        static BestiaryManager& GetSingleton() noexcept;

        void InitializeForms();
        void ResetToNewGame();
        void ResetStateForRevert();
        void OnGameLoadedOrStarted();

        void OnActorKilled(RE::Actor* a_victim, RE::Actor* a_killer);
        void OnCombatStateChanged(RE::Actor* a_actor, RE::Actor* a_target, bool a_entering);
        void PollCrosshairAndCombatTarget();
        void ClearCombatEdgeIfNotFighting();

        void RebuildUISnapshot();
        [[nodiscard]] UISnapshot GetUISnapshot() const;
        [[nodiscard]] LiveTargetHudSnapshot GetLiveTargetHud() const;

        void SaveCosave(SKSE::SerializationInterface* a_intfc);
        void LoadCosave(SKSE::SerializationInterface* a_intfc);
        void ReloadConfigAndRefresh();

        [[nodiscard]] static std::uint8_t ComputeMasteryTier(std::int32_t a_kills) noexcept;
        [[nodiscard]] static std::int32_t KillsNeededForNextTier(std::uint8_t a_tier) noexcept;
        [[nodiscard]] static std::string  FormatHuntersEdgeBonus(std::uint8_t a_tier);

    private:
        BestiaryManager() = default;

        struct ClassificationResult
        {
            bool             valid      = false;
            bool             isModded   = false;
            std::uint8_t     curatedIdx = 0;
            std::string      moddedKey;
            std::string      moddedName;
            std::string      sourcePlugin;
            CreatureCategory category   = CreatureCategory::Beasts;
        };

        void ClearStateUnlocked();
        [[nodiscard]] float GetCurrentGameDay() const;
        [[nodiscard]] ClassificationResult ClassifyActor(RE::Actor* a_actor) const;
        [[nodiscard]] SampledResistProfile SampleActorStats(RE::Actor* a_actor) const;
        void ApplyHuntersEdgeMainThread(std::uint8_t a_tier, const std::string& a_speciesName);
        void Notify(const std::string& a_msg) const;

        mutable std::mutex _mutex;
        mutable std::mutex _snapshotMutex;
        mutable std::mutex _hudMutex;

        // Resolved forms & race -> curated index lookup map
        std::unordered_map<RE::FormID, std::uint8_t> _raceToCurated;
        RE::TESFaction* _facVampire{ nullptr };
        RE::BGSKeyword* _kwDragon{ nullptr };
        RE::BGSKeyword* _kwUndead{ nullptr };
        RE::BGSKeyword* _kwDaedra{ nullptr };
        RE::BGSKeyword* _kwAnimal{ nullptr };
        RE::BGSKeyword* _kwCreature{ nullptr };
        RE::BGSKeyword* _kwDwarven{ nullptr };
        RE::BGSKeyword* _kwGhost{ nullptr };
        RE::BGSKeyword* _kwTroll{ nullptr };
        RE::BGSKeyword* _kwNPC{ nullptr };

        bool _renownModLoaded{ false };
        bool _estatesModLoaded{ false };
        bool _exchangeModLoaded{ false };

        // Persisted Bestiary State
        std::array<SpeciesProgress, kCuratedSpeciesCount> _curated{};
        std::unordered_map<std::string, ModdedSpeciesEntry> _modded;
        std::int32_t _totalMonstersSlain{ 0 };

        // Exact net-delta Hunter's Edge AV tracking (persisted in cosave -> ZERO stat leaks!)
        float        _appliedDmgMultDelta{ 0.0f };
        float        _appliedArmorDelta{ 0.0f };
        float        _appliedMagicResDelta{ 0.0f };
        std::string  _activeCombatEdgeText;

        UISnapshot            _snapshot{};
        LiveTargetHudSnapshot _liveHud{};
    };
}
