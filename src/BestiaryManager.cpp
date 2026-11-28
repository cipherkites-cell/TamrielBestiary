// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "BestiaryManager.h"
#include "Config.h"

namespace TamrielBestiary
{
    namespace
    {
        std::string TrimStr(std::string_view a_sv)
        {
            const auto first = a_sv.find_first_not_of(" \t\r\n");
            if (first == std::string_view::npos) return {};
            const auto last = a_sv.find_last_not_of(" \t\r\n");
            return std::string(a_sv.substr(first, last - first + 1));
        }

        bool WriteString(SKSE::SerializationInterface* a_intfc, const std::string& a_str)
        {
            const std::uint32_t len = static_cast<std::uint32_t>(std::min<std::size_t>(a_str.size(), 256));
            if (!a_intfc->WriteRecordData(len)) return false;
            return len == 0 || a_intfc->WriteRecordData(a_str.data(), len);
        }

        bool ReadString(SKSE::SerializationInterface* a_intfc, std::string& a_out)
        {
            std::uint32_t len = 0;
            if (!a_intfc->ReadRecordData(len)) return false;
            if (len > 512) return false;
            a_out.assign(len, '\0');
            return len == 0 || a_intfc->ReadRecordData(a_out.data(), len);
        }

        std::string ComputeHunterRankTitle(std::int32_t a_studied, std::int32_t a_grandmasters, std::int32_t a_kills)
        {
            if (a_grandmasters >= 10 || a_kills >= 400) return "大师级怪物屠戮者";
            if (a_studied >= 18 || a_kills >= 200)      return "泰姆瑞尔首席猎巫人";
            if (a_studied >= 10 || a_kills >= 80)       return "老练追踪者";
            if (a_studied >= 4  || a_kills >= 20)       return "野外博物学者";
            if (a_studied >= 1)                         return "学徒潜猎者";
            return "未染血的学者";
        }
    }

    BestiaryManager& BestiaryManager::GetSingleton() noexcept
    {
        static BestiaryManager instance;
        return instance;
    }

    void BestiaryManager::InitializeForms()
    {
        _raceToCurated.clear();

        auto mapRace = [&](RE::FormID a_id, std::uint8_t a_idx) {
            if (a_id != 0) _raceToCurated[a_id] = a_idx;
        };

        // Dragons (0..1)
        mapRace(FormIDs::kRaceDragon,          0);
        mapRace(FormIDs::kRaceAlduin,          0);
        mapRace(FormIDs::kRaceUndeadDragon,    1);

        // Undead (2..7)
        mapRace(FormIDs::kRaceDraugr,          2);
        mapRace(FormIDs::kRaceDraugrMagic,     2);
        mapRace(FormIDs::kRaceDragonPriest,    3);
        mapRace(FormIDs::kRaceSkeleton,        4);
        mapRace(FormIDs::kRaceWisp,            6);
        mapRace(FormIDs::kRaceWitchlight,      6);

        // Beasts (8..16)
        mapRace(FormIDs::kRaceTroll,           8);
        mapRace(FormIDs::kRaceTrollFrost,      8);
        mapRace(FormIDs::kRaceGiant,           9);
        mapRace(FormIDs::kRaceMammoth,         10);
        mapRace(FormIDs::kRaceSabreCat,        11);
        mapRace(FormIDs::kRaceSabreCatSnowy,   11);
        mapRace(FormIDs::kRaceBearBrown,       12);
        mapRace(FormIDs::kRaceBearBlack,       12);
        mapRace(FormIDs::kRaceBearSnow,        12);
        mapRace(FormIDs::kRaceWolf,            13);
        mapRace(FormIDs::kRaceSpider,          14);
        mapRace(FormIDs::kRaceSpiderLarge,     14);
        mapRace(FormIDs::kRaceSpiderGiant,     14);
        mapRace(FormIDs::kRaceChaurus,         15);
        mapRace(FormIDs::kRaceChaurusReaper,   15);
        mapRace(FormIDs::kRaceMudcrab,         16);
        mapRace(FormIDs::kRaceHorker,          16);
        mapRace(FormIDs::kRaceSkeever,         16);
        mapRace(FormIDs::kRaceSlaughterfish,   16);

        // Constructs (17..19)
        mapRace(FormIDs::kRaceDwemerSpider,    17);
        mapRace(FormIDs::kRaceDwemerSphere,    17);
        mapRace(FormIDs::kRaceDwemerCenturion, 18);

        // Daedra & Atronachs (20..23)
        mapRace(FormIDs::kRaceAtronachFlame,   20);
        mapRace(FormIDs::kRaceAtronachFrost,   21);
        mapRace(FormIDs::kRaceAtronachStorm,   22);
        mapRace(FormIDs::kRaceDremora,         23);

        // Fae & Cursed (24..27)
        mapRace(FormIDs::kRaceSpriggan,        24);
        mapRace(FormIDs::kRaceSprigganMatron,  24);
        mapRace(FormIDs::kRaceHagraven,        25);
        mapRace(FormIDs::kRaceFalmer,          26);
        mapRace(FormIDs::kRaceIceWraith,       27);
        mapRace(FormIDs::kRaceWerewolf,        27);

        // Soft DLC Races (Dawnguard + Dragonborn)
        if (auto* dh = RE::TESDataHandler::GetSingleton()) {
            auto mapDlc = [&](RE::FormID a_local, const char* a_mod, std::uint8_t a_idx) {
                if (auto* r = dh->LookupForm<RE::TESRace>(a_local, a_mod)) {
                    _raceToCurated[r->GetFormID()] = a_idx;
                }
            };
            mapDlc(FormIDs::kDLC1GargoyleLocal,    "Dawnguard.esm",  19);
            mapDlc(FormIDs::kDLC1VampLordLocal,    "Dawnguard.esm",   5);
            mapDlc(FormIDs::kDLC1ChaurusHuntLocal, "Dawnguard.esm",  15);
            mapDlc(FormIDs::kDLC1DeathHoundLocal,  "Dawnguard.esm",  13);

            mapDlc(FormIDs::kDLC2AshSpawnLocal,    "Dragonborn.esm",  7);
            mapDlc(FormIDs::kDLC2SeekerLocal,      "Dragonborn.esm", 23);
            mapDlc(FormIDs::kDLC2RieklingLocal,    "Dragonborn.esm", 27);
            mapDlc(FormIDs::kDLC2NetchLocal,       "Dragonborn.esm", 16);
            mapDlc(FormIDs::kDLC2WerebearLocal,    "Dragonborn.esm", 27);
        }

        _facVampire = RE::TESForm::LookupByID<RE::TESFaction>(FormIDs::kFacVampire);
        _kwDragon   = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwDragon);
        _kwUndead   = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwUndead);
        _kwDaedra   = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwDaedra);
        _kwAnimal   = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwAnimal);
        _kwCreature = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwCreature);
        _kwDwarven  = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwDwarven);
        _kwGhost    = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwGhost);
        _kwTroll    = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwTroll);
        _kwNPC      = RE::TESForm::LookupByID<RE::BGSKeyword>(FormIDs::kKwNPC);

        _renownModLoaded   = (GetModuleHandleW(L"TamrielRenown.dll") != nullptr);
        _estatesModLoaded  = (GetModuleHandleW(L"TamrielEstates.dll") != nullptr);
        _exchangeModLoaded = (GetModuleHandleW(L"SkyrimExchange.dll") != nullptr);

        SKSE::log::info("泰姆瑞尔图鉴：已将 {} 个原版／DLC 生物种族映射为 {} 条精选条目，并启用模组自动收录。",
            _raceToCurated.size(), kCuratedSpeciesCount);
    }

    void BestiaryManager::ClearStateUnlocked()
    {
        for (auto& c : _curated) c = SpeciesProgress{};
        _modded.clear();
        _totalMonstersSlain   = 0;
        _appliedDmgMultDelta  = 0.0f;
        _appliedArmorDelta    = 0.0f;
        _appliedMagicResDelta = 0.0f;
        _activeCombatEdgeText.clear();
    }

    void BestiaryManager::ResetToNewGame()
    {
        std::scoped_lock lock(_mutex);
        ClearStateUnlocked();
        std::scoped_lock hLock(_hudMutex);
        _liveHud = LiveTargetHudSnapshot{};
    }

    void BestiaryManager::ResetStateForRevert()
    {
        std::scoped_lock lock(_mutex);
        ClearStateUnlocked();
        std::scoped_lock hLock(_hudMutex);
        _liveHud = LiveTargetHudSnapshot{};
    }

    void BestiaryManager::OnGameLoadedOrStarted()
    {
        _renownModLoaded   = (GetModuleHandleW(L"TamrielRenown.dll") != nullptr);
        _estatesModLoaded  = (GetModuleHandleW(L"TamrielEstates.dll") != nullptr);
        _exchangeModLoaded = (GetModuleHandleW(L"SkyrimExchange.dll") != nullptr);

        ClearCombatEdgeIfNotFighting();
        RebuildUISnapshot();
    }

    float BestiaryManager::GetCurrentGameDay() const
    {
        if (auto* cal = RE::Calendar::GetSingleton()) {
            const float d = cal->GetDaysPassed();
            return std::isfinite(d) && d >= 0.0f ? d : 0.0f;
        }
        return 0.0f;
    }

    std::uint8_t BestiaryManager::ComputeMasteryTier(std::int32_t a_kills) noexcept
    {
        if (a_kills <= 0) return 0;
        const float sc = std::clamp(Config::GetSingleton().masteryKillScale, 0.40f, 2.50f);
        const std::int32_t t2 = std::max<std::int32_t>(2, static_cast<std::int32_t>(std::lround(5.0f * sc)));
        const std::int32_t t3 = std::max<std::int32_t>(t2 + 3, static_cast<std::int32_t>(std::lround(15.0f * sc)));
        const std::int32_t t4 = std::max<std::int32_t>(t3 + 5, static_cast<std::int32_t>(std::lround(35.0f * sc)));

        if (a_kills >= t4) return 4;
        if (a_kills >= t3) return 3;
        if (a_kills >= t2) return 2;
        return 1;
    }

    std::int32_t BestiaryManager::KillsNeededForNextTier(std::uint8_t a_tier) noexcept
    {
        const float sc = std::clamp(Config::GetSingleton().masteryKillScale, 0.40f, 2.50f);
        const std::int32_t t2 = std::max<std::int32_t>(2, static_cast<std::int32_t>(std::lround(5.0f * sc)));
        const std::int32_t t3 = std::max<std::int32_t>(t2 + 3, static_cast<std::int32_t>(std::lround(15.0f * sc)));
        const std::int32_t t4 = std::max<std::int32_t>(t3 + 5, static_cast<std::int32_t>(std::lround(35.0f * sc)));

        switch (a_tier) {
        case 0:  return 1;
        case 1:  return t2;
        case 2:  return t3;
        case 3:  return t4;
        default: return t4;
        }
    }

    std::string BestiaryManager::FormatHuntersEdgeBonus(std::uint8_t a_tier)
    {
        const auto& cfg = Config::GetSingleton();
        if (!cfg.enableHuntersEdge || a_tier == 0) {
            return "无（靠战斗研习，或启用猎手之锋）";
        }
        static constexpr std::array<float, 5> kDmgPct = { 0.0f, 3.0f, 6.0f, 10.0f, 15.0f };
        static constexpr std::array<float, 5> kArmor  = { 0.0f, 15.0f, 30.0f, 50.0f, 75.0f };
        static constexpr std::array<float, 5> kMagRes = { 0.0f, 0.0f, 5.0f, 8.0f, 12.0f };

        const float st = cfg.huntersEdgeStrength;
        const int dmg = static_cast<int>(std::lround(kDmgPct[std::min<std::uint8_t>(a_tier, 4)] * st));
        const int arm = static_cast<int>(std::lround(kArmor[std::min<std::uint8_t>(a_tier, 4)] * st));
        const int mrg = static_cast<int>(std::lround(kMagRes[std::min<std::uint8_t>(a_tier, 4)] * st));

        if (mrg > 0) {
            return std::format("+{}% 伤害 ｜ +{} 护甲 ｜ +{}% 法术抗性", dmg, arm, mrg);
        }
        return std::format("+{}% 伤害 ｜ +{} 护甲", dmg, arm);
    }

    BestiaryManager::ClassificationResult BestiaryManager::ClassifyActor(RE::Actor* a_actor) const
    {
        ClassificationResult res{};
        if (!a_actor || a_actor->IsPlayerRef()) return res;

        auto* race = a_actor->GetRace();
        if (!race) return res;

        // 1. Direct curated Race lookup (covers 95% of vanilla + Dawnguard + Dragonborn creatures!)
        if (auto it = _raceToCurated.find(race->GetFormID()); it != _raceToCurated.end()) {
            res.valid      = true;
            res.isModded   = false;
            res.curatedIdx = it->second;
            res.category   = kCuratedBestiary[res.curatedIdx].category;
            return res;
        }

        // 2. Humanoid Vampires (Nord/Imperial/Elf race with Vampire faction or ActorTypeUndead)
        const bool isUndead = _kwUndead && a_actor->HasKeyword(_kwUndead);
        const bool isVamp   = _facVampire && a_actor->IsInFaction(_facVampire);
        if (isVamp) {
            res.valid      = true;
            res.isModded   = false;
            res.curatedIdx = 5;  // Vampires & Nightlords
            res.category   = CreatureCategory::Undead;
            return res;
        }

        // 3. Skip ordinary living humanoids (Bandits, Guards, Townsfolk) — Bestiary focuses on MONSTERS & BEASTS!
        const bool isDragon   = _kwDragon && a_actor->HasKeyword(_kwDragon);
        const bool isDaedra   = _kwDaedra && a_actor->HasKeyword(_kwDaedra);
        const bool isDwarven  = _kwDwarven && a_actor->HasKeyword(_kwDwarven);
        const bool isGhost    = _kwGhost && a_actor->HasKeyword(_kwGhost);
        const bool isTroll    = _kwTroll && a_actor->HasKeyword(_kwTroll);
        const bool isAnimal   = _kwAnimal && a_actor->HasKeyword(_kwAnimal);
        const bool isCreature = _kwCreature && a_actor->HasKeyword(_kwCreature);
        const bool isNPC      = _kwNPC && a_actor->HasKeyword(_kwNPC);

        if (isNPC && !isUndead && !isDaedra && !isDragon && !isDwarven && !isGhost && !isCreature && !isAnimal) {
            return res;  // Ordinary mortal humanoid NPC
        }

        // 4. Fallback for modded / custom races (Mihail, SIC, Vigilant, Bruma, Beasts of Tamriel!)
        if (!Config::GetSingleton().autoCatalogModded) {
            // Still map generic keywords to closest curated category if auto-catalog is off
            if (isDragon)  { res.valid = true; res.curatedIdx = 0; res.category = CreatureCategory::Dragons; return res; }
            if (isGhost)   { res.valid = true; res.curatedIdx = 6; res.category = CreatureCategory::Undead;  return res; }
            if (isUndead)  { res.valid = true; res.curatedIdx = 2; res.category = CreatureCategory::Undead;  return res; }
            if (isDwarven) { res.valid = true; res.curatedIdx = 17; res.category = CreatureCategory::Constructs; return res; }
            if (isDaedra)  { res.valid = true; res.curatedIdx = 23; res.category = CreatureCategory::Daedra; return res; }
            if (isTroll)   { res.valid = true; res.curatedIdx = 8; res.category = CreatureCategory::Beasts;  return res; }
            return res;
        }

        // Build clean, stable modded species identity from Race plugin + local FormID (or Race name)
        std::string pluginName = "Modded";
        if (auto* file = race->GetFile(0)) {
            if (file->fileName[0] != '\0') {
                pluginName = file->fileName;
            }
        }

        std::string raceName = race->GetName() ? TrimStr(race->GetName()) : "";
        if (raceName.empty() && a_actor->GetName()) {
            raceName = TrimStr(a_actor->GetName());
        }
        if (raceName.empty()) {
            raceName = "未载生物";
        }

        res.valid        = true;
        res.isModded     = true;
        res.sourcePlugin = pluginName;
        res.moddedName   = raceName;
        res.moddedKey    = std::format("{}|{}", pluginName, raceName);

        if (isDragon)       res.category = CreatureCategory::Dragons;
        else if (isUndead || isGhost) res.category = CreatureCategory::Undead;
        else if (isDwarven) res.category = CreatureCategory::Constructs;
        else if (isDaedra)  res.category = CreatureCategory::Daedra;
        else                res.category = CreatureCategory::ModdedSpecies;

        return res;
    }

    SampledResistProfile BestiaryManager::SampleActorStats(RE::Actor* a_actor) const
    {
        SampledResistProfile p{};
        if (!a_actor) return p;
        auto* avo = a_actor->AsActorValueOwner();
        if (!avo) return p;

        p.hasLiveSample = true;
        p.resistFire    = std::clamp(avo->GetActorValue(RE::ActorValue::kResistFire),    -100.0f, 100.0f);
        p.resistFrost   = std::clamp(avo->GetActorValue(RE::ActorValue::kResistFrost),   -100.0f, 100.0f);
        p.resistShock   = std::clamp(avo->GetActorValue(RE::ActorValue::kResistShock),   -100.0f, 100.0f);
        p.resistMagic   = std::clamp(avo->GetActorValue(RE::ActorValue::kResistMagic),   -100.0f, 100.0f);
        p.resistPoison  = std::clamp(avo->GetActorValue(RE::ActorValue::kPoisonResist),  -100.0f, 100.0f);
        p.resistDisease = std::clamp(avo->GetActorValue(RE::ActorValue::kResistDisease), -100.0f, 100.0f);
        p.armorRating   = std::max(0.0f, avo->GetActorValue(RE::ActorValue::kDamageResist));
        p.maxHealth     = std::max(1.0f, avo->GetPermanentActorValue(RE::ActorValue::kHealth));
        p.highestLevel  = static_cast<std::int32_t>(a_actor->GetLevel());
        return p;
    }

    void BestiaryManager::ApplyHuntersEdgeMainThread(std::uint8_t a_tier, const std::string& a_speciesName)
    {
        auto* ui = RE::UI::GetSingleton();
        if (ui && ui->IsMenuOpen(RE::MainMenu::MENU_NAME)) return;

        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;
        auto* avo = player->AsActorValueOwner();
        if (!avo) return;

        const auto& cfg = Config::GetSingleton();
        float wantDmg = 0.0f;
        float wantArm = 0.0f;
        float wantMag = 0.0f;

        if (cfg.enabled && cfg.enableHuntersEdge && a_tier > 0) {
            static constexpr std::array<float, 5> kDmgMult = { 0.0f, 0.03f, 0.06f, 0.10f, 0.15f };
            static constexpr std::array<float, 5> kArmor   = { 0.0f, 15.0f, 30.0f, 50.0f, 75.0f };
            static constexpr std::array<float, 5> kMagRes  = { 0.0f,  0.0f,  5.0f,  8.0f, 12.0f };

            const auto idx = std::min<std::uint8_t>(a_tier, 4);
            const float s  = cfg.huntersEdgeStrength;
            wantDmg = kDmgMult[idx] * s;
            wantArm = kArmor[idx] * s;
            wantMag = kMagRes[idx] * s;
        }

        std::scoped_lock lock(_mutex);
        auto diffApply = [&](RE::ActorValue a_av, float a_want, float& a_cur) {
            const float d = a_want - a_cur;
            if (std::fabs(d) >= 0.002f) {
                avo->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, a_av, d);
                a_cur = a_want;
            }
        };

        diffApply(RE::ActorValue::kAttackDamageMult, wantDmg, _appliedDmgMultDelta);
        diffApply(RE::ActorValue::kDamageResist,     wantArm, _appliedArmorDelta);
        diffApply(RE::ActorValue::kResistMagic,      wantMag, _appliedMagicResDelta);

        if (a_tier > 0 && cfg.enableHuntersEdge && !a_speciesName.empty()) {
            _activeCombatEdgeText = std::format("{} ({}): {}", a_speciesName, GetMasteryTierName(a_tier), FormatHuntersEdgeBonus(a_tier));
        } else {
            _activeCombatEdgeText.clear();
        }
    }

    void BestiaryManager::ClearCombatEdgeIfNotFighting()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || !player->IsInCombat()) {
            ApplyHuntersEdgeMainThread(0, {});
        }
    }

    void BestiaryManager::OnActorKilled(RE::Actor* a_victim, RE::Actor* a_killer)
    {
        if (!a_victim || !Config::GetSingleton().enabled) return;

        const bool byPlayer = (a_killer == nullptr) || a_killer->IsPlayerRef() || a_killer->IsPlayerTeammate();
        if (!byPlayer) return;

        const auto cls = ClassifyActor(a_victim);
        if (!cls.valid) return;

        const auto sample = SampleActorStats(a_victim);
        const float curDay = GetCurrentGameDay();
        std::string toast;

        {
            std::scoped_lock lock(_mutex);
            ++_totalMonstersSlain;

            if (!cls.isModded) {
                auto& prog = _curated[cls.curatedIdx];
                const bool wasDiscovered = prog.discovered;
                const std::uint8_t prevTier = ComputeMasteryTier(prog.kills);

                prog.discovered = true;
                ++prog.kills;
                if (prog.firstSeenDay < 0.0f) prog.firstSeenDay = curDay;
                if (sample.hasLiveSample) {
                    const std::int32_t bestLv = std::max(prog.sampled.highestLevel, sample.highestLevel);
                    prog.sampled = sample;
                    prog.sampled.highestLevel = bestLv;
                }

                const std::uint8_t newTier = ComputeMasteryTier(prog.kills);
                const char* nm = kCuratedBestiary[cls.curatedIdx].name;
                if (!wasDiscovered) {
                    toast = std::format("泰姆瑞尔图鉴：新条目解锁 —— [{}]！按 [{}] 查看弱点。",
                        nm, Config::VirtualKeyToLabel(Config::GetSingleton().toggleKeyVK));
                } else if (newTier > prevTier) {
                    toast = std::format("泰姆瑞尔图鉴：{} 精通已达成 {}！", nm, GetMasteryTierName(newTier));
                }
            } else {
                auto& entry = _modded[cls.moddedKey];
                const bool isNew = (entry.kills == 0);
                const std::uint8_t prevTier = ComputeMasteryTier(entry.kills);

                if (isNew) {
                    entry.key          = cls.moddedKey;
                    entry.name         = cls.moddedName;
                    entry.sourcePlugin = cls.sourcePlugin;
                    entry.category     = CreatureCategory::ModdedSpecies;
                    entry.firstSeenDay = curDay;
                }
                ++entry.kills;
                if (sample.hasLiveSample) {
                    const std::int32_t bestLv = std::max(entry.sampled.highestLevel, sample.highestLevel);
                    entry.sampled = sample;
                    entry.sampled.highestLevel = bestLv;
                }

                const std::uint8_t newTier = ComputeMasteryTier(entry.kills);
                if (isNew) {
                    toast = std::format("泰姆瑞尔图鉴：已收录模组生物 [{}]（{}）！按 [{}]。",
                        entry.name, entry.sourcePlugin, Config::VirtualKeyToLabel(Config::GetSingleton().toggleKeyVK));
                } else if (newTier > prevTier) {
                    toast = std::format("泰姆瑞尔图鉴：{} 精通已达成 {}！", entry.name, GetMasteryTierName(newTier));
                }
            }
        }

        if (!toast.empty()) {
            Notify(toast);
        }

        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this]() {
                ClearCombatEdgeIfNotFighting();
                PollCrosshairAndCombatTarget();
            });
        }
    }

    void BestiaryManager::OnCombatStateChanged(RE::Actor* a_actor, RE::Actor* a_target, bool a_entering)
    {
        if (!Config::GetSingleton().enabled) return;

        RE::Actor* enemy = nullptr;
        if (a_actor && !a_actor->IsPlayerRef()) {
            enemy = a_actor;
        } else if (a_target && !a_target->IsPlayerRef()) {
            enemy = a_target;
        }

        if (!a_entering || !enemy || enemy->IsDead()) {
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([this]() { ClearCombatEdgeIfNotFighting(); });
            }
            return;
        }

        const auto cls = ClassifyActor(enemy);
        if (!cls.valid) return;

        const auto sample = SampleActorStats(enemy);
        std::uint8_t tier = 0;
        std::string spName;

        {
            std::scoped_lock lock(_mutex);
            if (!cls.isModded) {
                auto& prog = _curated[cls.curatedIdx];
                if (sample.hasLiveSample) {
                    const std::int32_t bestLv = std::max(prog.sampled.highestLevel, sample.highestLevel);
                    prog.sampled = sample;
                    prog.sampled.highestLevel = bestLv;
                }
                tier   = ComputeMasteryTier(prog.kills);
                spName = kCuratedBestiary[cls.curatedIdx].name;
            } else {
                if (auto it = _modded.find(cls.moddedKey); it != _modded.end()) {
                    if (sample.hasLiveSample) it->second.sampled = sample;
                    tier   = ComputeMasteryTier(it->second.kills);
                    spName = it->second.name;
                }
            }
        }

        if (tier > 0) {
            if (auto* tasks = SKSE::GetTaskInterface()) {
                tasks->AddTask([this, tier, spName]() {
                    ApplyHuntersEdgeMainThread(tier, spName);
                });
            }
        }
    }

    void BestiaryManager::PollCrosshairAndCombatTarget()
    {
        const auto& cfg = Config::GetSingleton();
        if (!cfg.enabled || !cfg.showTargetHudCard) {
            std::scoped_lock hLock(_hudMutex);
            _liveHud.visible = false;
            return;
        }

        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;

        RE::Actor* targetActor = nullptr;

        // 1. Check live crosshair target first (instant Witcher-sense enemy scan!)
        if (auto* pick = RE::CrosshairPickData::GetSingleton()) {
            const auto handle = pick->GetActiveTarget();
            if (handle) {
                RE::TESObjectREFRPtr refPtr;
                if (RE::LookupReferenceByHandle(handle.native_handle(), refPtr) && refPtr) {
                    if (auto* a = refPtr->As<RE::Actor>(); a && !a->IsPlayerRef() && !a->IsDead()) {
                        targetActor = a;
                    }
                }
            }
        }

        // 2. Fallback to current combat target if fighting!
        if (!targetActor && player->IsInCombat()) {
            const auto cHandle = player->GetActorRuntimeData().currentCombatTarget;
            if (cHandle) {
                RE::ActorPtr actorPtr;
                if (RE::LookupReferenceByHandle(cHandle.native_handle(), actorPtr) && actorPtr && !actorPtr->IsDead()) {
                    targetActor = actorPtr.get();
                }
            }
        }

        if (!targetActor) {
            std::scoped_lock hLock(_hudMutex);
            _liveHud.visible = false;
            if (!player->IsInCombat() && (_appliedDmgMultDelta != 0.0f || _appliedArmorDelta != 0.0f)) {
                ApplyHuntersEdgeMainThread(0, {});
            }
            return;
        }

        // 只对敌对目标弹出弱点卡：友军、随从、被召唤单位与中立单位一律不显示
        const bool isFriendly =
            targetActor->IsPlayerTeammate() ||
            targetActor->IsCommandedActor() ||
            targetActor->IsSummonedByPlayer();

        const bool isHostile =
            !isFriendly &&
            (targetActor->IsHostileToActor(player) ||
             targetActor->IsAngryWithPlayer() ||
             player->IsCombatTarget(targetActor) ||
             targetActor->IsCombatTarget(player));

        if (!isHostile) {
            std::scoped_lock hLock(_hudMutex);
            _liveHud.visible = false;
            if (!player->IsInCombat() && (_appliedDmgMultDelta != 0.0f || _appliedArmorDelta != 0.0f)) {
                ApplyHuntersEdgeMainThread(0, {});
            }
            return;
        }

        const auto cls = ClassifyActor(targetActor);
        if (!cls.valid) {
            std::scoped_lock hLock(_hudMutex);
            _liveHud.visible = false;
            return;
        }

        const auto liveStats = SampleActorStats(targetActor);
        LiveTargetHudSnapshot hud{};
        hud.displayName  = (targetActor->GetName() && targetActor->GetName()[0] != '\0') ? targetActor->GetName() : "Creature";
        hud.category     = cls.category;
        hud.isModded     = cls.isModded;
        hud.targetLevel  = liveStats.highestLevel;
        hud.resistFire   = liveStats.resistFire;
        hud.resistFrost  = liveStats.resistFrost;
        hud.resistShock  = liveStats.resistShock;
        hud.resistMagic  = liveStats.resistMagic;
        hud.resistPoison = liveStats.resistPoison;
        hud.armorRating  = liveStats.armorRating;

        {
            std::scoped_lock lock(_mutex);
            if (!cls.isModded) {
                const auto& def  = kCuratedBestiary[cls.curatedIdx];
                const auto& prog = _curated[cls.curatedIdx];
                hud.speciesName = def.name;
                hud.kills       = prog.kills;
                hud.discovered  = prog.discovered || !cfg.fogOfWarMode;
                hud.masteryTier = ComputeMasteryTier(prog.kills);
                hud.quickTip    = def.weaknessHint;
            } else {
                auto it = _modded.find(cls.moddedKey);
                hud.speciesName = cls.moddedName;
                hud.kills       = (it != _modded.end()) ? it->second.kills : 0;
                hud.discovered  = (hud.kills > 0) || !cfg.fogOfWarMode;
                hud.masteryTier = ComputeMasteryTier(hud.kills);
                hud.quickTip    = std::format("模组生物（{}）—— 实时属性扫描", cls.sourcePlugin);
            }
        }

        if (!hud.discovered && !cfg.showHudForUnstudied) {
            std::scoped_lock hLock(_hudMutex);
            _liveHud.visible = false;
            return;
        }

        hud.visible = true;
        hud.huntersEdgeText = FormatHuntersEdgeBonus(hud.masteryTier);

        // Keep Hunter's Edge synced cleanly during combat with this species
        if (player->IsInCombat() && hud.masteryTier > 0) {
            ApplyHuntersEdgeMainThread(hud.masteryTier, hud.speciesName);
        }

        {
            std::scoped_lock hLock(_hudMutex);
            _liveHud = std::move(hud);
        }
    }

    LiveTargetHudSnapshot BestiaryManager::GetLiveTargetHud() const
    {
        std::scoped_lock hLock(_hudMutex);
        return _liveHud;
    }

    void BestiaryManager::RebuildUISnapshot()
    {
        UISnapshot snap{};
        snap.currentGameDay    = GetCurrentGameDay();
        snap.renownModLoaded   = _renownModLoaded;
        snap.estatesModLoaded  = _estatesModLoaded;
        snap.exchangeModLoaded = _exchangeModLoaded;

        const auto& cfg = Config::GetSingleton();

        {
            std::scoped_lock lock(_mutex);
            snap.totalMonstersSlain   = _totalMonstersSlain;
            snap.activeCombatEdgeText = _activeCombatEdgeText;
            snap.entries.reserve(kCuratedSpeciesCount + _modded.size());

            for (std::size_t i = 0; i < kCuratedSpeciesCount; ++i) {
                const auto& def  = kCuratedBestiary[i];
                const auto& prog = _curated[i];
                const std::uint8_t tier = ComputeMasteryTier(prog.kills);
                const bool visible = prog.discovered || !cfg.fogOfWarMode;

                if (prog.discovered) ++snap.curatedDiscovered;
                if (tier >= 4)       ++snap.grandmasterCount;

                BestiaryEntryView v{};
                v.entryId       = def.key;
                v.name          = visible ? def.name : "???（未知威胁）";
                v.subtitle      = visible ? def.latinTag : "在野外击杀一个样本即可解锁档案";
                v.category      = def.category;
                v.isModded      = false;
                v.discovered    = visible;
                v.masteryTier   = tier;
                v.kills         = prog.kills;
                v.nextTierKills = KillsNeededForNextTier(tier);
                v.firstSeenDay  = prog.firstSeenDay;
                v.habitat       = def.habitat;
                v.threatRating  = def.threatRating;
                v.weaknessHint  = def.weaknessHint;
                v.alchemyPrep   = def.alchemyPrep;
                v.trophies      = def.trophies;
                v.loreEntry     = def.loreEntry;
                v.tacticsEntry  = def.tacticsEntry;
                v.masterLore    = def.masterLore;

                if (prog.sampled.hasLiveSample) {
                    v.resists = prog.sampled;
                } else {
                    v.resists.hasLiveSample = false;
                    v.resists.resistFire    = def.baseFire;
                    v.resists.resistFrost   = def.baseFrost;
                    v.resists.resistShock   = def.baseShock;
                    v.resists.resistMagic   = def.baseMagic;
                    v.resists.resistPoison  = def.basePoison;
                    v.resists.resistDisease = def.baseDisease;
                }

                snap.entries.push_back(std::move(v));
            }

            // Append auto-cataloged Modded Creatures (sorted alphabetically)
            std::vector<const ModdedSpeciesEntry*> moddedList;
            moddedList.reserve(_modded.size());
            for (const auto& [k, m] : _modded) moddedList.push_back(&m);
            std::sort(moddedList.begin(), moddedList.end(), [](const auto* a, const auto* b) {
                return a->name < b->name;
            });

            for (const auto* m : moddedList) {
                ++snap.moddedDiscovered;
                const std::uint8_t tier = ComputeMasteryTier(m->kills);
                if (tier >= 4) ++snap.grandmasterCount;

                BestiaryEntryView v{};
                v.entryId       = m->key;
                v.name          = m->name;
                v.subtitle      = std::format("自动收录的模组生物（{}）", m->sourcePlugin);
                v.category      = CreatureCategory::ModdedSpecies;
                v.isModded      = true;
                v.discovered    = true;
                v.masteryTier   = tier;
                v.kills         = m->kills;
                v.nextTierKills = KillsNeededForNextTier(tier);
                v.firstSeenDay  = m->firstSeenDay;
                v.habitat       = std::format("出自 {}", m->sourcePlugin);
                v.threatRating  = m->sampled.highestLevel >= 35 ? "模组绝顶威胁" : (m->sampled.highestLevel >= 18 ? "高威胁" : "野外威胁");
                v.weaknessHint  = "下方为实时采样的抗性（直接读取你的载入列表！）。";
                v.alchemyPrep   = "针对数值最低的元素栏下手，避开免疫系别。";
                v.trophies      = "模组专属战利品与采集物";
                v.loreEntry     = std::format("帝国泰姆瑞尔档案之外的罕见生物，首次交战时自「{}」自动录档。", m->sourcePlugin);
                v.tacticsEntry  = "上方所有抗性与护甲数值皆采自你游戏中的真实样本——对 Requiem、Know Your Enemy 及各类生物大修同样精确。";
                v.masterLore    = std::format("大师记录：你已击倒 {} 个 {}（最高记录等级 {}）。", m->kills, m->name, m->sampled.highestLevel);
                v.resists       = m->sampled;
                snap.entries.push_back(std::move(v));
            }
        }

        snap.hunterRankTitle = ComputeHunterRankTitle(
            snap.curatedDiscovered + snap.moddedDiscovered,
            snap.grandmasterCount,
            snap.totalMonstersSlain);

        {
            std::scoped_lock sLock(_snapshotMutex);
            _snapshot = std::move(snap);
        }
    }

    UISnapshot BestiaryManager::GetUISnapshot() const
    {
        std::scoped_lock sLock(_snapshotMutex);
        return _snapshot;
    }

    void BestiaryManager::Notify(const std::string& a_msg) const
    {
        if (!Config::GetSingleton().enableNotifications || a_msg.empty()) return;
        RE::SendHUDMessage::ShowHUDMessage(a_msg.c_str());
    }

    void BestiaryManager::ReloadConfigAndRefresh()
    {
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([this]() {
                if (!Config::GetSingleton().enableHuntersEdge || !Config::GetSingleton().enabled) {
                    ApplyHuntersEdgeMainThread(0, {});
                }
                RebuildUISnapshot();
            });
        }
    }

    void BestiaryManager::SaveCosave(SKSE::SerializationInterface* a_intfc)
    {
        std::scoped_lock lock(_mutex);
        if (!a_intfc->OpenRecord(kCosaveStateRecord, kCosaveVersion)) {
            SKSE::log::error("TamrielBestiary: Failed opening cosave record.");
            return;
        }

        a_intfc->WriteRecordData(_totalMonstersSlain);
        a_intfc->WriteRecordData(_appliedDmgMultDelta);
        a_intfc->WriteRecordData(_appliedArmorDelta);
        a_intfc->WriteRecordData(_appliedMagicResDelta);

        const std::uint32_t curCount = static_cast<std::uint32_t>(kCuratedSpeciesCount);
        a_intfc->WriteRecordData(curCount);
        for (const auto& c : _curated) {
            const std::uint8_t disc = c.discovered ? 1u : 0u;
            const std::uint8_t hasS = c.sampled.hasLiveSample ? 1u : 0u;
            a_intfc->WriteRecordData(disc);
            a_intfc->WriteRecordData(c.kills);
            a_intfc->WriteRecordData(c.firstSeenDay);
            a_intfc->WriteRecordData(hasS);
            a_intfc->WriteRecordData(c.sampled.resistFire);
            a_intfc->WriteRecordData(c.sampled.resistFrost);
            a_intfc->WriteRecordData(c.sampled.resistShock);
            a_intfc->WriteRecordData(c.sampled.resistMagic);
            a_intfc->WriteRecordData(c.sampled.resistPoison);
            a_intfc->WriteRecordData(c.sampled.resistDisease);
            a_intfc->WriteRecordData(c.sampled.armorRating);
            a_intfc->WriteRecordData(c.sampled.maxHealth);
            a_intfc->WriteRecordData(c.sampled.highestLevel);
        }

        const std::uint32_t modCount = static_cast<std::uint32_t>(std::min<std::size_t>(_modded.size(), 256));
        a_intfc->WriteRecordData(modCount);
        std::uint32_t written = 0;
        for (const auto& [k, m] : _modded) {
            if (written++ >= modCount) break;
            WriteString(a_intfc, m.key);
            WriteString(a_intfc, m.name);
            WriteString(a_intfc, m.sourcePlugin);
            a_intfc->WriteRecordData(m.kills);
            a_intfc->WriteRecordData(m.firstSeenDay);
            a_intfc->WriteRecordData(m.sampled.resistFire);
            a_intfc->WriteRecordData(m.sampled.resistFrost);
            a_intfc->WriteRecordData(m.sampled.resistShock);
            a_intfc->WriteRecordData(m.sampled.resistMagic);
            a_intfc->WriteRecordData(m.sampled.resistPoison);
            a_intfc->WriteRecordData(m.sampled.resistDisease);
            a_intfc->WriteRecordData(m.sampled.armorRating);
            a_intfc->WriteRecordData(m.sampled.maxHealth);
            a_intfc->WriteRecordData(m.sampled.highestLevel);
        }
    }

    void BestiaryManager::LoadCosave(SKSE::SerializationInterface* a_intfc)
    {
        std::scoped_lock lock(_mutex);
        ClearStateUnlocked();

        std::uint32_t type = 0, version = 0, length = 0;
        while (a_intfc->GetNextRecordInfo(type, version, length)) {
            if (type != kCosaveStateRecord || version != kCosaveVersion) continue;

            if (!a_intfc->ReadRecordData(_totalMonstersSlain)) break;
            if (!a_intfc->ReadRecordData(_appliedDmgMultDelta)) break;
            if (!a_intfc->ReadRecordData(_appliedArmorDelta)) break;
            if (!a_intfc->ReadRecordData(_appliedMagicResDelta)) break;

            std::uint32_t curCount = 0;
            if (!a_intfc->ReadRecordData(curCount)) break;
            for (std::uint32_t i = 0; i < curCount; ++i) {
                SpeciesProgress sp{};
                std::uint8_t disc = 0, hasS = 0;
                if (!a_intfc->ReadRecordData(disc)) break;
                if (!a_intfc->ReadRecordData(sp.kills)) break;
                if (!a_intfc->ReadRecordData(sp.firstSeenDay)) break;
                if (!a_intfc->ReadRecordData(hasS)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.resistFire)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.resistFrost)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.resistShock)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.resistMagic)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.resistPoison)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.resistDisease)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.armorRating)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.maxHealth)) break;
                if (!a_intfc->ReadRecordData(sp.sampled.highestLevel)) break;

                sp.discovered = (disc != 0);
                sp.sampled.hasLiveSample = (hasS != 0);
                if (i < kCuratedSpeciesCount) _curated[i] = sp;
            }

            std::uint32_t modCount = 0;
            if (a_intfc->ReadRecordData(modCount)) {
                for (std::uint32_t i = 0; i < std::min<std::uint32_t>(modCount, 256u); ++i) {
                    ModdedSpeciesEntry m{};
                    m.category = CreatureCategory::ModdedSpecies;
                    m.sampled.hasLiveSample = true;
                    if (!ReadString(a_intfc, m.key)) break;
                    if (!ReadString(a_intfc, m.name)) break;
                    if (!ReadString(a_intfc, m.sourcePlugin)) break;
                    if (!a_intfc->ReadRecordData(m.kills)) break;
                    if (!a_intfc->ReadRecordData(m.firstSeenDay)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.resistFire)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.resistFrost)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.resistShock)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.resistMagic)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.resistPoison)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.resistDisease)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.armorRating)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.maxHealth)) break;
                    if (!a_intfc->ReadRecordData(m.sampled.highestLevel)) break;
                    if (!m.key.empty()) _modded[m.key] = std::move(m);
                }
            }
        }
    }
}
