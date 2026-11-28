// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

namespace TamrielBestiary
{
    class Localization
    {
    public:
        static Localization& GetSingleton() noexcept
        {
            static Localization instance;
            return instance;
        }

        static std::filesystem::path GetTranslationsDir()
        {
            return std::filesystem::path("Data") / "SKSE" / "Plugins" / "TamrielBestiary" / "Translations";
        }

        void Load(std::string_view a_langCode)
        {
            std::scoped_lock lock(_mutex);
            _strings.clear();
            _activeLanguage = a_langCode.empty() ? "en" : std::string(a_langCode);

            const auto dir = GetTranslationsDir();
            LoadFileUnlocked(dir / "en.json");
            if (_activeLanguage != "en") {
                LoadFileUnlocked(dir / (_activeLanguage + ".json"));
            }
        }

        [[nodiscard]] const char* Tr(std::string_view a_key, const char* a_fallback) const
        {
            std::scoped_lock lock(_mutex);
            if (auto it = _strings.find(std::string(a_key)); it != _strings.end()) {
                return it->second.c_str();
            }
            return a_fallback;
        }

    private:
        Localization() = default;

        void LoadFileUnlocked(const std::filesystem::path& a_path)
        {
            std::error_code ec;
            if (!std::filesystem::exists(a_path, ec)) return;
            try {
                std::ifstream f(a_path);
                nlohmann::json j;
                f >> j;
                if (!j.is_object()) return;
                for (auto it = j.begin(); it != j.end(); ++it) {
                    if (!it.key().empty() && it.key()[0] == '_') continue;
                    if (it.value().is_string()) {
                        _strings[it.key()] = it.value().get<std::string>();
                    }
                }
            } catch (const std::exception& e) {
                SKSE::log::warn("TamrielBestiary: Failed parsing translation {}: {}", a_path.string(), e.what());
            }
        }

        mutable std::mutex                           _mutex;
        std::string                                  _activeLanguage{ "en" };
        std::unordered_map<std::string, std::string> _strings;
    };
}
