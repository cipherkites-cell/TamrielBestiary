// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

#include <initializer_list>
#include <utility>

#include "BestiaryData.h"

namespace TamrielBestiary
{
    class BestiaryUI
    {
    public:
        static BestiaryUI& GetSingleton() noexcept;

        void InitThemeAndFonts();
        void RebuildFontsIfNeeded();
        void RenderMainCodex();
        void RenderLiveTargetHud(const LiveTargetHudSnapshot& a_hud);

        void StartKeybindCapture() noexcept { _capturingKeybind.store(true, std::memory_order_release); }
        void CancelKeybindCapture() noexcept { _capturingKeybind.store(false, std::memory_order_release); }
        void FinishKeybindCapture(std::uint32_t a_vk);
        [[nodiscard]] bool IsCapturingKeybind() const noexcept { return _capturingKeybind.load(std::memory_order_acquire); }

        void PushStatus(std::string a_msg, bool a_isError = false);

    private:
        BestiaryUI() = default;

        void RenderEncyclopediaTab(const UISnapshot& a_snap);
        void RenderDossierPanel(const BestiaryEntryView& a_entry);
        void RenderSettingsTab(const UISnapshot& a_snap);
        void DrawResistBadge(const char* a_label, float a_pct);
        void DrawResistBadges(std::initializer_list<std::pair<const char*, float>> a_items);

        float   _appliedScale{ -1.0f };
        ImFont* _fontRegular{ nullptr };
        ImFont* _fontTitle{ nullptr };

        std::atomic<bool> _capturingKeybind{ false };

        int         _selectedCategory{ -1 };  // -1 = All Categories
        std::string _selectedEntryId{ "draugr" };
        char        _searchBuf[64]{};

        mutable std::mutex _statusMutex;
        std::string        _statusMessage;
        bool               _statusIsError{ false };
        double             _statusUntilTime{ 0.0 };
    };
}
