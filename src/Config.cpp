// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Config.h"

namespace TamrielBestiary
{
    Config& Config::GetSingleton() noexcept
    {
        static Config instance;
        return instance;
    }

    std::filesystem::path Config::GetConfigPath()
    {
        return std::filesystem::path("Data") / "SKSE" / "Plugins" / "TamrielBestiary.json";
    }

    void Config::ApplyPreset(BestiaryPreset a_preset)
    {
        switch (a_preset) {
        case BestiaryPreset::WitcherHunter:
            showTargetHudCard   = true;
            showHudForUnstudied = true;
            fogOfWarMode        = true;
            autoCatalogModded   = true;
            enableHuntersEdge   = true;
            huntersEdgeStrength = 1.00f;
            masteryKillScale    = 1.00f;
            break;

        case BestiaryPreset::ScholarCodex:
            showTargetHudCard   = true;
            showHudForUnstudied = true;
            fogOfWarMode        = true;
            autoCatalogModded   = true;
            enableHuntersEdge   = false;
            huntersEdgeStrength = 1.00f;
            masteryKillScale    = 1.00f;
            break;

        case BestiaryPreset::GrandHunter:
            showTargetHudCard   = true;
            showHudForUnstudied = true;
            fogOfWarMode        = false;
            autoCatalogModded   = true;
            enableHuntersEdge   = true;
            huntersEdgeStrength = 1.40f;
            masteryKillScale    = 0.65f;
            break;
        }
    }

    void Config::Load()
    {
        const auto path = GetConfigPath();
        if (!std::filesystem::exists(path)) {
            SKSE::log::info("TamrielBestiary: {} not found; using built-in Witcher Hunter defaults.", path.string());
            return;
        }

        try {
            std::ifstream f(path);
            nlohmann::json j;
            f >> j;

            auto readBool = [&](const char* k, bool& dst) {
                if (j.contains(k) && j[k].is_boolean()) dst = j[k].get<bool>();
            };
            auto readFloat = [&](const char* k, float& dst, float lo, float hi) {
                if (j.contains(k) && j[k].is_number()) dst = std::clamp(j[k].get<float>(), lo, hi);
            };
            auto readInt = [&](const char* k, int& dst, int lo, int hi) {
                if (j.contains(k) && j[k].is_number_integer()) dst = std::clamp(j[k].get<int>(), lo, hi);
            };

            readBool("enabled", enabled);
            if (j.contains("language") && j["language"].is_string()) {
                language = j["language"].get<std::string>();
            }
            if (j.contains("toggleKeyVK") && j["toggleKeyVK"].is_number_unsigned()) {
                toggleKeyVK = std::clamp(j["toggleKeyVK"].get<std::uint32_t>(), 0x08u, 0xFEu);
            }
            readBool("pauseGameWhenOpen", pauseGameWhenOpen);
            readFloat("uiScale", uiScale, 0.80f, 2.50f);
            readBool("enableNotifications", enableNotifications);

            readBool("showTargetHudCard", showTargetHudCard);
            readInt("targetHudCorner", targetHudCorner, 0, 2);
            readBool("showHudForUnstudied", showHudForUnstudied);

            readBool("fogOfWarMode", fogOfWarMode);
            readBool("autoCatalogModded", autoCatalogModded);
            readBool("enableHuntersEdge", enableHuntersEdge);
            readFloat("huntersEdgeStrength", huntersEdgeStrength, 0.25f, 2.00f);
            readFloat("masteryKillScale", masteryKillScale, 0.40f, 2.50f);

            SKSE::log::info("TamrielBestiary: Loaded config (enabled={}, hotkey={}, hud={}, edge={}).",
                enabled, VirtualKeyToLabel(toggleKeyVK), showTargetHudCard, enableHuntersEdge);
        } catch (const std::exception& e) {
            SKSE::log::error("TamrielBestiary: Failed parsing {}: {}", path.string(), e.what());
        }
    }

    void Config::Save() const
    {
        try {
            const auto path = GetConfigPath();
            std::filesystem::create_directories(path.parent_path());

            nlohmann::json j = {
                { "enabled", enabled },
                { "language", language },
                { "toggleKeyVK", toggleKeyVK },
                { "pauseGameWhenOpen", pauseGameWhenOpen },
                { "uiScale", uiScale },
                { "enableNotifications", enableNotifications },
                { "showTargetHudCard", showTargetHudCard },
                { "targetHudCorner", targetHudCorner },
                { "showHudForUnstudied", showHudForUnstudied },
                { "fogOfWarMode", fogOfWarMode },
                { "autoCatalogModded", autoCatalogModded },
                { "enableHuntersEdge", enableHuntersEdge },
                { "huntersEdgeStrength", huntersEdgeStrength },
                { "masteryKillScale", masteryKillScale }
            };

            const auto tmp = path.string() + ".tmp";
            {
                std::ofstream out(tmp, std::ios::trunc);
                out << j.dump(2) << '\n';
            }
            std::error_code ec;
            std::filesystem::rename(tmp, path, ec);
            if (ec) {
                std::filesystem::copy_file(tmp, path, std::filesystem::copy_options::overwrite_existing, ec);
                std::filesystem::remove(tmp, ec);
            }
        } catch (const std::exception& e) {
            SKSE::log::error("TamrielBestiary: Failed saving config: {}", e.what());
        }
    }

    std::string Config::VirtualKeyToLabel(std::uint32_t a_vk)
    {
        if (a_vk >= VK_F1 && a_vk <= VK_F12) {
            return std::format("F{}", (a_vk - VK_F1) + 1);
        }
        switch (a_vk) {
        case VK_INSERT:   return "Insert";
        case VK_DELETE:   return "Delete";
        case VK_HOME:     return "Home";
        case VK_END:      return "End";
        case VK_PRIOR:    return "PageUp";
        case VK_NEXT:     return "PageDown";
        case VK_OEM_3:    return "Tilde";
        case VK_TAB:      return "Tab";
        case VK_BACK:     return "Backspace";
        case VK_SPACE:    return "Space";
        case VK_RETURN:   return "Enter";
        default:
            if (a_vk >= 'A' && a_vk <= 'Z') return std::string(1, static_cast<char>(a_vk));
            if (a_vk >= '0' && a_vk <= '9') return std::string(1, static_cast<char>(a_vk));
            return std::format("VK 0x{:02X}", a_vk);
        }
    }

    std::uint32_t Config::VirtualKeyToDXScanCode(std::uint32_t a_vk)
    {
        if (a_vk >= VK_F1 && a_vk <= VK_F10) {
            return 0x3Bu + (a_vk - VK_F1);
        }
        switch (a_vk) {
        case VK_F11:    return 0x57u;
        case VK_F12:    return 0x58u;
        case VK_ESCAPE: return 0x01u;
        case VK_TAB:    return 0x0Fu;
        case VK_BACK:   return 0x0Eu;
        case VK_RETURN: return 0x1Cu;
        case VK_SPACE:  return 0x39u;
        case VK_OEM_3:  return 0x29u;
        case VK_INSERT: return 0xD2u;
        case VK_DELETE: return 0xD3u;
        case VK_HOME:   return 0xC7u;
        case VK_END:    return 0xCFu;
        case VK_PRIOR:  return 0xC9u;
        case VK_NEXT:   return 0xD1u;
        default:
            return static_cast<std::uint32_t>(MapVirtualKeyW(a_vk, MAPVK_VK_TO_VSC));
        }
    }

    std::uint32_t Config::DXScanCodeToVirtualKey(std::uint32_t a_scanCode)
    {
        if (a_scanCode >= 0x3Bu && a_scanCode <= 0x44u) {
            return VK_F1 + (a_scanCode - 0x3Bu);
        }
        switch (a_scanCode) {
        case 0x57u: return VK_F11;
        case 0x58u: return VK_F12;
        case 0x01u: return VK_ESCAPE;
        case 0x0Fu: return VK_TAB;
        case 0x0Eu: return VK_BACK;
        case 0x1Cu: return VK_RETURN;
        case 0x39u: return VK_SPACE;
        case 0x29u: return VK_OEM_3;
        case 0xD2u: return VK_INSERT;
        case 0xD3u: return VK_DELETE;
        case 0xC7u: return VK_HOME;
        case 0xCFu: return VK_END;
        case 0xC9u: return VK_PRIOR;
        case 0xD1u: return VK_NEXT;
        default: {
            const auto vk = static_cast<std::uint32_t>(MapVirtualKeyW(a_scanCode & 0x7Fu, MAPVK_VSC_TO_VK_EX));
            return vk != 0 ? vk : 0;
        }
        }
    }
}
