// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "BestiaryUI.h"
#include "BestiaryManager.h"
#include "Config.h"
#include "Localization.h"
#include "OverlayRenderer.h"
#include "TextureLoader.h"
#include "imgui_impl_dx11.h"

namespace TamrielBestiary
{
    namespace
    {
        bool ContainsCaseInsensitive(std::string_view a_haystack, std::string_view a_needle)
        {
            if (a_needle.empty()) return true;
            auto toLower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
            std::string h(a_haystack.size(), '\0');
            std::string n(a_needle.size(), '\0');
            std::transform(a_haystack.begin(), a_haystack.end(), h.begin(), toLower);
            std::transform(a_needle.begin(), a_needle.end(), n.begin(), toLower);
            return h.find(n) != std::string::npos;
        }

        ImVec4 MasteryColor(std::uint8_t a_tier) noexcept
        {
            switch (a_tier) {
            case 4:  return ImVec4(0.98f, 0.82f, 0.34f, 1.0f);  // Grandmaster Gold
            case 3:  return ImVec4(0.76f, 0.56f, 0.98f, 1.0f);  // Veteran Violet
            case 2:  return ImVec4(0.38f, 0.88f, 0.96f, 1.0f);  // Studied Cyan
            case 1:  return ImVec4(0.42f, 0.90f, 0.58f, 1.0f);  // Tracked Emerald
            default: return ImVec4(0.58f, 0.56f, 0.52f, 1.0f);  // Unstudied Slate
            }
        }

        const char* MasteryPips(std::uint8_t a_tier) noexcept
        {
            switch (a_tier) {
            case 4:  return "[IV]";
            case 3:  return "[III]";
            case 2:  return "[II]";
            case 1:  return "[I]";
            default: return "[--]";
            }
        }
    }

    BestiaryUI& BestiaryUI::GetSingleton() noexcept
    {
        static BestiaryUI instance;
        return instance;
    }

    void BestiaryUI::InitThemeAndFonts()
    {
        auto& io = ImGui::GetIO();
        const auto& cfg = Config::GetSingleton();

        // 界面缩放必须同时作用于字形与样式：只把窗口尺寸乘上 scale、字号不动，字就会越放越小。
        const float uiScale   = std::clamp(cfg.uiScale, 0.80f, 2.50f);
        // 字号按比例重建，但封顶 1.6x：全汉字图集的位图会随字号平方增长，再往上是拿内存换清晰度，
        // 超出部分交给 FontGlobalScale 做轻量拉伸。
        const float fontScale = std::clamp(uiScale, 0.80f, 1.60f);

        io.Fonts->Clear();
        // 中文汉化：两个字号 + 全汉字范围，图集需要更宽的位图
        io.Fonts->TexDesiredWidth = 8192;

        // 中文汉化：覆盖全部 CJK 统一汉字 + 中文标点 + 全角符号，
        // 避免 GetGlyphRangesChineseSimplifiedCommon 缺字（如“锭/陲/盔”）。
        static const ImWchar kCjkFullRanges[] = {
            0x0020, 0x00FF,
            0x2000, 0x206F,
            0x3000, 0x303F,
            0x4E00, 0x9FFF,
            0xFF00, 0xFFEF,
            0
        };

        static const ImWchar kLatinExtRanges[] = {
            0x0020, 0x00FF,
            0x0100, 0x024F,
            0x0400, 0x04FF,
            0x2010, 0x205E,
            0x2190, 0x2199,
            0
        };

        auto loadFontWithUnicode = [&](float a_size, bool a_mergeCjk) -> ImFont* {
            ImFontConfig baseCfg{};
            baseCfg.OversampleH = 1;
            baseCfg.OversampleV = 1;

            ImFont* font = nullptr;
            const char* primaryPaths[] = {
                "C:/Windows/Fonts/segoeui.ttf",
                "C:/Windows/Fonts/arial.ttf"
            };
            for (const char* p : primaryPaths) {
                if (std::filesystem::exists(p)) {
                    font = io.Fonts->AddFontFromFileTTF(p, a_size, &baseCfg, kLatinExtRanges);
                    if (font) break;
                }
            }
            if (!font) font = io.Fonts->AddFontDefault();

            if (a_mergeCjk) {
                ImFontConfig mergeCfg{};
                mergeCfg.MergeMode = true;
                mergeCfg.PixelSnapH = true;
                const char* cjkPaths[] = {
                    "C:/Windows/Fonts/msyh.ttc",
                    "C:/Windows/Fonts/simhei.ttf",
                    "C:/Windows/Fonts/meiryo.ttc",
                    "C:/Windows/Fonts/malgun.ttf"
                };
                for (const char* p : cjkPaths) {
                    if (std::filesystem::exists(p)) {
                        io.Fonts->AddFontFromFileTTF(p, a_size, &mergeCfg, kCjkFullRanges);
                        break;
                    }
                }
            }
            return font;
        };

        // 中文汉化：界面文案已硬编码为中文，CJK 字形无条件合并，
        // 避免 language 配置项缺省/拼写差异导致中文变成方块。
        const bool wantCjk = true;

        _fontRegular = loadFontWithUnicode(19.0f * fontScale, wantCjk);
        _fontTitle   = loadFontWithUnicode(27.0f * fontScale, wantCjk);
        io.FontDefault = _fontRegular;
        io.FontGlobalScale = uiScale / fontScale;
        _appliedScale = uiScale;

        // Witcher 3 Dark Leather, Obsidian & Aged Gold Bestiary Theme
        ImGuiStyle& st = ImGui::GetStyle();
        st = ImGuiStyle{};   // 从默认值重置：ScaleAllSizes 每次都基于基准值，避免反复重建时尺寸累乘
        st.WindowPadding     = ImVec2(18.0f, 15.0f);
        st.FramePadding      = ImVec2(10.0f, 6.0f);
        st.ItemSpacing       = ImVec2(10.0f, 8.0f);
        st.WindowRounding    = 8.0f;
        st.ChildRounding     = 6.0f;
        st.FrameRounding     = 5.0f;
        st.TabRounding       = 5.0f;
        st.GrabRounding      = 4.0f;
        st.WindowBorderSize  = 1.5f;
        st.FrameBorderSize   = 1.0f;

        auto& c = st.Colors;
        c[ImGuiCol_WindowBg]            = ImVec4(0.06f, 0.06f, 0.08f, 0.96f);
        c[ImGuiCol_ChildBg]             = ImVec4(0.09f, 0.08f, 0.10f, 0.94f);
        c[ImGuiCol_PopupBg]             = ImVec4(0.08f, 0.08f, 0.10f, 0.98f);
        c[ImGuiCol_Border]              = ImVec4(0.74f, 0.57f, 0.24f, 0.58f);
        c[ImGuiCol_Text]                = ImVec4(0.94f, 0.91f, 0.84f, 1.00f);
        c[ImGuiCol_TextDisabled]        = ImVec4(0.58f, 0.55f, 0.50f, 1.00f);
        c[ImGuiCol_TitleBg]             = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
        c[ImGuiCol_TitleBgActive]       = ImVec4(0.14f, 0.11f, 0.09f, 1.00f);
        c[ImGuiCol_FrameBg]             = ImVec4(0.13f, 0.12f, 0.15f, 1.00f);
        c[ImGuiCol_FrameBgHovered]      = ImVec4(0.21f, 0.19f, 0.22f, 1.00f);
        c[ImGuiCol_FrameBgActive]       = ImVec4(0.28f, 0.22f, 0.14f, 1.00f);
        c[ImGuiCol_Button]              = ImVec4(0.24f, 0.19f, 0.10f, 0.95f);
        c[ImGuiCol_ButtonHovered]       = ImVec4(0.40f, 0.30f, 0.14f, 1.00f);
        c[ImGuiCol_ButtonActive]        = ImVec4(0.54f, 0.41f, 0.17f, 1.00f);
        c[ImGuiCol_Header]              = ImVec4(0.32f, 0.24f, 0.12f, 0.88f);
        c[ImGuiCol_HeaderHovered]       = ImVec4(0.46f, 0.35f, 0.16f, 0.94f);
        c[ImGuiCol_HeaderActive]        = ImVec4(0.56f, 0.43f, 0.18f, 1.00f);
        c[ImGuiCol_Tab]                 = ImVec4(0.11f, 0.10f, 0.13f, 1.00f);
        c[ImGuiCol_TabHovered]          = ImVec4(0.36f, 0.27f, 0.13f, 1.00f);
        c[ImGuiCol_TabSelected]         = ImVec4(0.46f, 0.34f, 0.14f, 1.00f);
        c[ImGuiCol_SliderGrab]          = ImVec4(0.86f, 0.70f, 0.28f, 1.00f);
        c[ImGuiCol_SliderGrabActive]    = ImVec4(0.98f, 0.82f, 0.36f, 1.00f);
        c[ImGuiCol_CheckMark]           = ImVec4(0.94f, 0.78f, 0.32f, 1.00f);
        c[ImGuiCol_Separator]           = ImVec4(0.68f, 0.54f, 0.22f, 0.42f);

        // 内边距、行高、滚动条、复选框等一并随缩放走，否则字放大了控件还是原来那么细
        st.ScaleAllSizes(uiScale);
    }

    void BestiaryUI::RebuildFontsIfNeeded()
    {
        const float want = std::clamp(Config::GetSingleton().uiScale, 0.80f, 2.50f);
        if (want > _appliedScale + 0.005f || want < _appliedScale - 0.005f) {
            InitThemeAndFonts();
            ImGui::GetIO().Fonts->Build();
            // 强制 backend 下一帧重建字体纹理与管线状态
            ImGui_ImplDX11_InvalidateDeviceObjects();
        }
    }

    void BestiaryUI::FinishKeybindCapture(std::uint32_t a_vk)
    {
        auto& cfg = Config::GetSingleton();
        cfg.toggleKeyVK = a_vk;
        cfg.Save();
        _capturingKeybind.store(false, std::memory_order_release);
        PushStatus(std::format("图鉴热键已改为 [{}]（单键，无组合键）。", Config::VirtualKeyToLabel(a_vk)), false);
    }

    void BestiaryUI::PushStatus(std::string a_msg, bool a_isError)
    {
        std::scoped_lock lock(_statusMutex);
        _statusMessage = std::move(a_msg);
        _statusIsError = a_isError;
        _statusUntilTime = ImGui::GetCurrentContext() ? (ImGui::GetTime() + 6.0) : 6.0;
    }

    namespace
    {
        std::string FormatResistBadgeText(const char* a_label, float a_pct)
        {
            const int pct = static_cast<int>(std::lround(a_pct));
            if (pct <= -15) return std::format("{} 弱点（{}%）", a_label, pct);
            if (pct >= 95)  return std::format("{} 免疫", a_label);
            if (pct >= 20)  return std::format("{} +{}%", a_label, pct);
            return std::format("{} {}%", a_label, pct);
        }
    }

    void BestiaryUI::DrawResistBadges(std::initializer_list<std::pair<const char*, float>> a_items)
    {
        const ImGuiStyle& st = ImGui::GetStyle();
        const float rightEdge = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
        bool first = true;
        for (const auto& kv : a_items) {
            const char* label = kv.first;
            const float pct = kv.second;
            const float w = ImGui::CalcTextSize(FormatResistBadgeText(label, pct).c_str()).x + st.FramePadding.x * 2.0f;
            if (!first && ImGui::GetItemRectMax().x + st.ItemSpacing.x + w <= rightEdge)
                ImGui::SameLine();
            DrawResistBadge(label, pct);
            first = false;
        }
    }

    void BestiaryUI::DrawResistBadge(const char* a_label, float a_pct)
    {
        const int pct = static_cast<int>(std::lround(a_pct));
        ImVec4 bg, fg;
        const std::string txt = FormatResistBadgeText(a_label, a_pct);

        if (pct <= -15) {
            bg = ImVec4(0.50f, 0.12f, 0.10f, 0.92f);
            fg = ImVec4(1.00f, 0.62f, 0.48f, 1.00f);
        } else if (pct >= 95) {
            bg = ImVec4(0.24f, 0.14f, 0.38f, 0.92f);
            fg = ImVec4(0.84f, 0.72f, 1.00f, 1.00f);
        } else if (pct >= 20) {
            bg = ImVec4(0.10f, 0.28f, 0.42f, 0.92f);
            fg = ImVec4(0.56f, 0.86f, 1.00f, 1.00f);
        } else {
            bg = ImVec4(0.18f, 0.18f, 0.21f, 0.85f);
            fg = ImVec4(0.82f, 0.80f, 0.75f, 1.00f);
        }

        ImGui::PushStyleColor(ImGuiCol_Button, bg);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, bg);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, bg);
        ImGui::PushStyleColor(ImGuiCol_Text, fg);
        ImGui::SmallButton(txt.c_str());
        ImGui::PopStyleColor(4);
    }

    void BestiaryUI::RenderLiveTargetHud(const LiveTargetHudSnapshot& a_hud)
    {
        const auto& cfg = Config::GetSingleton();
        const auto& io  = ImGui::GetIO();
        const float pad = 22.0f;

        ImVec2 pos{}, pivot{};
        if (cfg.targetHudCorner == 1) {
            pos = ImVec2(pad, pad);
            pivot = ImVec2(0.0f, 0.0f);
        } else if (cfg.targetHudCorner == 2) {
            pos = ImVec2(io.DisplaySize.x - pad, io.DisplaySize.y - pad);
            pivot = ImVec2(1.0f, 1.0f);
        } else {
            pos = ImVec2(io.DisplaySize.x - pad, pad);
            pivot = ImVec2(1.0f, 0.0f);
        }

        ImGui::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
        ImGui::SetNextWindowBgAlpha(0.88f);
        ImGui::SetNextWindowSizeConstraints(ImVec2(340.0f * cfg.uiScale, 0.0f), ImVec2(760.0f * cfg.uiScale, 900.0f));

        constexpr ImGuiWindowFlags kHudFlags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoNav |
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoFocusOnAppearing;

        if (!ImGui::Begin("TamrielBestiaryLiveHud", nullptr, kHudFlags)) {
            ImGui::End();
            return;
        }

        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.38f, 1.0f), "%s", a_hud.displayName.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("等级 %d", a_hud.targetLevel);

        if (!a_hud.discovered) {
            ImGui::TextColored(ImVec4(0.74f, 0.72f, 0.68f, 1.0f), "未知威胁 —— 击杀后方可记录弱点");
            ImGui::TextDisabled("类别：%s  |  按 [%s] 打开图鉴",
                GetCategoryName(a_hud.category), Config::VirtualKeyToLabel(cfg.toggleKeyVK).c_str());
        } else {
            ImGui::TextColored(MasteryColor(a_hud.masteryTier), "%s（%s · 击杀 %d）",
                a_hud.speciesName.c_str(), GetMasteryTierName(a_hud.masteryTier), a_hud.kills);

            DrawResistBadges({
                { "火焰", a_hud.resistFire },  { "寒霜", a_hud.resistFrost }, { "闪电", a_hud.resistShock },
                { "魔法", a_hud.resistMagic }, { "毒素", a_hud.resistPoison } });

            if (cfg.enableHuntersEdge && a_hud.masteryTier > 0) {
                ImGui::TextColored(ImVec4(0.42f, 0.92f, 0.60f, 1.0f), "锋刃：%s", a_hud.huntersEdgeText.c_str());
            }
        }

        ImGui::End();
    }

    void BestiaryUI::RenderMainCodex()
    {
        const auto& cfg = Config::GetSingleton();
        const auto& loc = Localization::GetSingleton();
        const auto snap = BestiaryManager::GetSingleton().GetUISnapshot();

        const auto& io = ImGui::GetIO();
        const float winW = std::min(io.DisplaySize.x * 0.89f, 1380.0f * cfg.uiScale);
        const float winH = std::min(io.DisplaySize.y * 0.89f, 840.0f * cfg.uiScale);

        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(winW, winH), ImGuiCond_Always);

        constexpr ImGuiWindowFlags kFlags =
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoTitleBar;

        if (!ImGui::Begin("TamrielBestiaryCodex", nullptr, kFlags)) {
            ImGui::End();
            return;
        }

        // Header bar
        if (_fontTitle) ImGui::PushFont(_fontTitle);
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.38f, 1.0f), "%s", loc.Tr("ui.title", "泰姆瑞尔图鉴"));
        if (_fontTitle) ImGui::PopFont();

        ImGui::SameLine();
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.0f * cfg.uiScale);
        ImGui::TextColored(ImVec4(0.70f, 0.74f, 0.82f, 1.0f),
            "v1.0.0  |  %s  |  已研习：%d/%zu  |  模组记录：%d  |  累计击杀：%d",
            snap.hunterRankTitle.c_str(),
            snap.curatedDiscovered, kCuratedSpeciesCount,
            snap.moddedDiscovered,
            snap.totalMonstersSlain);

        const std::string closeLabel = std::format("{} [{}]", loc.Tr("ui.close", "关闭"), Config::VirtualKeyToLabel(cfg.toggleKeyVK));
        const ImGuiStyle& st = ImGui::GetStyle();
        // 宽度按当前字号算（文本宽 + 两侧 frame padding），高度交给 ImGui 自适应，
        // 否则固定 30px 高会把放大的文字压成一条
        const float closeW = ImGui::CalcTextSize(closeLabel.c_str()).x + st.FramePadding.x * 2.0f;
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - closeW);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 4.0f * cfg.uiScale);
        if (ImGui::Button(closeLabel.c_str())) {
            OverlayRenderer::GetSingleton().SetOpen(false);
        }

        ImGui::Separator();

        {
            std::scoped_lock lock(_statusMutex);
            if (!_statusMessage.empty() && ImGui::GetTime() <= _statusUntilTime) {
                const ImVec4 col = _statusIsError
                    ? ImVec4(0.98f, 0.44f, 0.40f, 1.0f)
                    : ImVec4(0.42f, 0.92f, 0.62f, 1.0f);
                ImGui::TextColored(col, ">> %s", _statusMessage.c_str());
            }
        }

        if (ImGui::BeginTabBar("BestiaryTabs")) {
            if (ImGui::BeginTabItem(loc.Tr("tab.codex", "怪物插画百科"))) {
                RenderEncyclopediaTab(snap);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem(loc.Tr("tab.settings", "界面、热键与预设"))) {
                RenderSettingsTab(snap);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }

        ImGui::End();
    }

    void BestiaryUI::RenderEncyclopediaTab(const UISnapshot& a_snap)
    {
        const auto& cfg = Config::GetSingleton();
        // Category filter buttons & search bar
        auto catBtn = [&](const char* a_lbl, int a_cat) {
            const bool active = (_selectedCategory == a_cat);
            if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.50f, 0.37f, 0.14f, 1.0f));
            if (ImGui::SmallButton(a_lbl)) _selectedCategory = a_cat;
            if (active) ImGui::PopStyleColor();
        };

        catBtn("全部", -1);   ImGui::SameLine();
        catBtn("龙类", 0);    ImGui::SameLine();
        catBtn("不死", 1);    ImGui::SameLine();
        catBtn("野兽", 2);    ImGui::SameLine();
        catBtn("造物", 3);    ImGui::SameLine();
        catBtn("迪德拉", 4);  ImGui::SameLine();
        catBtn("精怪", 5);    ImGui::SameLine();
        catBtn("模组", 6);

        ImGui::Spacing();
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint("##BestiarySearch", "搜索生物…", _searchBuf, sizeof(_searchBuf));
        ImGui::Spacing();

        const float availW = ImGui::GetContentRegionAvail().x;
        const float leftW  = availW * 0.33f;

        // Left Column: Categorized Monster Tree (Witcher 3 Style!)
        ImGui::BeginChild("MonsterTree", ImVec2(leftW, 0.0f), ImGuiChildFlags_Border);
        const BestiaryEntryView* selectedView = nullptr;
        const BestiaryEntryView* firstVisible = nullptr;

        for (int c = 0; c < static_cast<int>(kCategoryCount); ++c) {
            if (_selectedCategory >= 0 && _selectedCategory != c) continue;

            // Count entries matching filter in this category
            std::vector<const BestiaryEntryView*> group;
            for (const auto& e : a_snap.entries) {
                if (static_cast<int>(e.category) != c) continue;
                if (_searchBuf[0] != '\0' && !ContainsCaseInsensitive(e.name, _searchBuf) &&
                    !ContainsCaseInsensitive(e.habitat, _searchBuf)) {
                    continue;
                }
                group.push_back(&e);
            }
            if (group.empty()) continue;

            const std::string hdr = std::format("{} ({})", GetCategoryName(static_cast<CreatureCategory>(c)), group.size());
            if (ImGui::CollapsingHeader(hdr.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                for (const auto* e : group) {
                    if (!firstVisible) firstVisible = e;
                    const bool isSel = (_selectedEntryId == e->entryId);
                    if (isSel) selectedView = e;

                    ImGui::PushStyleColor(ImGuiCol_Text, e->discovered ? MasteryColor(e->masteryTier) : ImVec4(0.50f, 0.49f, 0.46f, 1.0f));
                    const std::string rowLbl = std::format("{}  {}##ent_{}", MasteryPips(e->masteryTier), e->name, e->entryId);
                    if (ImGui::Selectable(rowLbl.c_str(), isSel)) {
                        _selectedEntryId = e->entryId;
                        selectedView = e;
                    }
                    ImGui::PopStyleColor();
                }
            }
        }
        ImGui::EndChild();

        if (!selectedView && firstVisible) {
            selectedView = firstVisible;
            _selectedEntryId = firstVisible->entryId;
        }

        ImGui::SameLine();

        // Right Column: Full-Page Illustrated Witcher 3 Dossier
        ImGui::BeginChild("MonsterDossier", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);
        if (selectedView) {
            RenderDossierPanel(*selectedView);
        } else {
            ImGui::TextDisabled("没有匹配的生物。");
        }
        ImGui::EndChild();
    }

    void BestiaryUI::RenderDossierPanel(const BestiaryEntryView& a_entry)
    {
        const auto& cfg = Config::GetSingleton();

        // Top row: Illustrated Parchment Plate (Left) + Core Bio & Mastery Progress (Right)
        const ImTextureID plateTex = TextureLoader::GetSingleton().GetCategoryPlate(a_entry.category);
        const float imgSize = 220.0f * std::clamp(cfg.uiScale, 0.85f, 2.50f);

        if (ImGui::BeginTable("DossierTop", 2, ImGuiTableFlags_SizingFixedFit)) {
            ImGui::TableSetupColumn("Art", ImGuiTableColumnFlags_WidthFixed, imgSize + 14.0f);
            ImGui::TableSetupColumn("Meta", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            if (plateTex) {
                const ImVec4 tint = a_entry.discovered
                    ? ImVec4(1.0f, 1.0f, 1.0f, 1.0f)
                    : ImVec4(0.18f, 0.18f, 0.20f, 0.90f);  // Silhouette tint in Fog-of-War!
                ImGui::Image(plateTex, ImVec2(imgSize, imgSize), ImVec2(0, 0), ImVec2(1, 1), tint, ImVec4(0.75f, 0.58f, 0.24f, 0.72f));
            }

            ImGui::TableSetColumnIndex(1);
            if (_fontTitle) ImGui::PushFont(_fontTitle);
            ImGui::TextColored(ImVec4(0.98f, 0.82f, 0.38f, 1.0f), "%s", a_entry.name.c_str());
            if (_fontTitle) ImGui::PopFont();

            ImGui::TextDisabled("%s  |  %s", a_entry.subtitle.c_str(), GetCategoryName(a_entry.category));
            ImGui::Spacing();

            if (!a_entry.discovered) {
                ImGui::TextColored(ImVec4(0.92f, 0.70f, 0.38f, 1.0f), "状态：未发现的样本（战争迷雾）");
                ImGui::TextWrapped("在天际遭遇并击杀至少一个样本，方可解锁实时抗性分析、战术笔记、炼金处理与猎手之锋的精通加成。");
                ImGui::Spacing();
                ImGui::TextDisabled("提示：可在设置页关闭战争迷雾，自由浏览整部图鉴。");
            } else {
                ImGui::Text("栖息地：%s", a_entry.habitat.c_str());
                ImGui::Text("威胁评级：%s", a_entry.threatRating.c_str());
                if (a_entry.resists.hasLiveSample && a_entry.resists.highestLevel > 0) {
                    ImGui::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f),
                        "实时采样样本：等级 %d ｜ 基础生命 %.0f ｜ 护甲 %.0f",
                        a_entry.resists.highestLevel, a_entry.resists.maxHealth, a_entry.resists.armorRating);
                }

                ImGui::Spacing();
                ImGui::TextColored(MasteryColor(a_entry.masteryTier),
                    "精通：%s（击杀 %d）", GetMasteryTierName(a_entry.masteryTier), a_entry.kills);

                const float prog = (a_entry.masteryTier >= 4)
                    ? 1.0f
                    : std::clamp(static_cast<float>(a_entry.kills) / static_cast<float>(std::max(1, a_entry.nextTierKills)), 0.0f, 1.0f);
                const std::string barLbl = (a_entry.masteryTier >= 4)
                    ? "大师 · 已完研"
                    : std::format("{} / {} 击杀可进阶下一精通", a_entry.kills, a_entry.nextTierKills);

                ImGui::PushStyleColor(ImGuiCol_PlotHistogram, MasteryColor(a_entry.masteryTier));
                ImGui::ProgressBar(prog, ImVec2(-1.0f, 18.0f * cfg.uiScale), barLbl.c_str());
                ImGui::PopStyleColor();

                ImGui::Spacing();
                ImGui::TextColored(ImVec4(0.42f, 0.92f, 0.60f, 1.0f), "猎手之锋：%s",
                    BestiaryManager::FormatHuntersEdgeBonus(a_entry.masteryTier).c_str());
            }

            ImGui::EndTable();
        }

        if (!a_entry.discovered) return;

        ImGui::Separator();

        // Tactical Live Resistance & Weakness Matrix
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f),
            a_entry.resists.hasLiveSample
                ? "实时抗性与弱点档案（采自你的载入列表）"
                : "估算抗性与弱点档案（交战后方得实测值）");

        DrawResistBadges({
            { "火焰", a_entry.resists.resistFire },  { "寒霜", a_entry.resists.resistFrost },
            { "闪电", a_entry.resists.resistShock }, { "魔法", a_entry.resists.resistMagic },
            { "毒素", a_entry.resists.resistPoison }, { "疾病", a_entry.resists.resistDisease } });

        ImGui::Spacing();
        ImGui::Separator();

        // Structured Witcher-Style Sections
        ImGui::TextColored(ImVec4(1.00f, 0.62f, 0.44f, 1.0f), "关键弱点与对策：");
        ImGui::TextWrapped("%s", a_entry.weaknessHint.c_str());

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.44f, 0.92f, 0.64f, 1.0f), "推荐炼金与备战：");
        ImGui::TextWrapped("%s", a_entry.alchemyPrep.c_str());

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.96f, 0.82f, 0.42f, 1.0f), "可采战利品与掉落：");
        ImGui::TextWrapped("%s", a_entry.trophies.c_str());

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.92f, 0.86f, 0.72f, 1.0f), "学者野外见闻：");
        ImGui::TextWrapped("%s", a_entry.loreEntry.c_str());

        ImGui::Spacing();
        ImGui::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "战斗战术：");
        ImGui::TextWrapped("%s", a_entry.tacticsEntry.c_str());

        if (a_entry.masteryTier >= 3) {
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.98f, 0.82f, 0.34f, 1.0f), "老练／大师洞见：");
            ImGui::TextWrapped("%s", a_entry.masterLore.c_str());
        }
    }

    void BestiaryUI::RenderSettingsTab(const UISnapshot& a_snap)
    {
        auto& cfg = Config::GetSingleton();
        bool changed = false;

        ImGui::BeginChild("BestiarySettings", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Border);

        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "一键图鉴预设");
        if (ImGui::Button("猎魔猎人（推荐）")) {
            cfg.ApplyPreset(BestiaryPreset::WitcherHunter);
            cfg.Save();
            BestiaryManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("已应用「猎魔猎人」预设。", false);
        }
        if (ImGui::Button("学者典籍（无属性加成）")) {
            cfg.ApplyPreset(BestiaryPreset::ScholarCodex);
            cfg.Save();
            BestiaryManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("已应用「学者典籍」预设（猎手之锋的加成已一并清除）。", false);
        }
        if (ImGui::Button("大猎手（全解锁＋速成）")) {
            cfg.ApplyPreset(BestiaryPreset::GrandHunter);
            cfg.Save();
            BestiaryManager::GetSingleton().ReloadConfigAndRefresh();
            PushStatus("已应用「大猎手」预设（整部图鉴已解锁）。", false);
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.96f, 0.80f, 0.36f, 1.0f), "单键热键（无需 Shift／Ctrl 组合！）");

        changed |= ImGui::Checkbox("启用泰姆瑞尔图鉴", &cfg.enabled);
        changed |= ImGui::Checkbox("图鉴开启时暂停游戏", &cfg.pauseGameWhenOpen);
        changed |= ImGui::Checkbox("显示发现与精通通知", &cfg.enableNotifications);

        const bool capturing = _capturingKeybind.load(std::memory_order_acquire);
        const std::string keyLbl = capturing
            ? "现在请按任意一个键……（ESC 取消）"
            : std::format("图鉴热键：[{}]（点击改绑）", Config::VirtualKeyToLabel(cfg.toggleKeyVK));
        if (ImGui::Button(keyLbl.c_str())) {
            if (capturing) CancelKeybindCapture();
            else StartKeybindCapture();
        }
        ImGui::SetNextItemWidth(-1.0f);
        changed |= ImGui::SliderFloat("界面缩放", &cfg.uiScale, 0.80f, 2.50f, "%.2fx");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.56f, 0.84f, 0.98f, 1.0f), "实时目标弱点悬浮卡（战斗中零按键！）");

        changed |= ImGui::Checkbox("瞄准／交战时显示紧凑目标弱点卡", &cfg.showTargetHudCard);
        changed |= ImGui::Checkbox("首次击杀前显示「未知威胁」卡", &cfg.showHudForUnstudied);

        const char* corners[] = { "右上（推荐）", "左上", "右下" };
        ImGui::SetNextItemWidth(-1.0f);
        changed |= ImGui::Combo("目标悬浮卡方位", &cfg.targetHudCorner, corners, 3);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.42f, 0.92f, 0.60f, 1.0f), "发现、模组物种与猎手之锋精通");

        changed |= ImGui::Checkbox("战争迷雾模式（遭遇前隐藏未发现条目）", &cfg.fogOfWarMode);
        changed |= ImGui::Checkbox("自动收录自定义模组生物（Mihail、SIC、Vigilant 等）", &cfg.autoCatalogModded);
        changed |= ImGui::Checkbox("启用猎手之锋战斗精通加成（一至四阶）", &cfg.enableHuntersEdge);

        ImGui::SetNextItemWidth(-1.0f);
        changed |= ImGui::SliderFloat("猎手之锋加成强度", &cfg.huntersEdgeStrength, 0.25f, 2.00f, "%.2fx");
        ImGui::SetNextItemWidth(-1.0f);
        changed |= ImGui::SliderFloat("每阶精通所需击杀数倍率", &cfg.masteryKillScale, 0.40f, 2.00f, "%.2fx");

        if (!a_snap.activeCombatEdgeText.empty()) {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.42f, 0.92f, 0.60f, 1.0f), "当前生效的锋刃：%s", a_snap.activeCombatEdgeText.c_str());
        }

        if (changed) {
            cfg.Save();
            BestiaryManager::GetSingleton().ReloadConfigAndRefresh();
        }

        ImGui::EndChild();
    }
}
