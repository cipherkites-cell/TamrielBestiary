// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#pragma once

#include "BestiaryData.h"

namespace TamrielBestiary
{
    class TextureLoader
    {
    public:
        static TextureLoader& GetSingleton() noexcept;

        // Loads all 7 Witcher-style parchment category plates cleanly on the DX11 device via Windows WIC
        void LoadAllPlates(ID3D11Device* a_device);
        [[nodiscard]] ImTextureID GetCategoryPlate(CreatureCategory a_cat) const noexcept;

    private:
        TextureLoader() = default;

        static ID3D11ShaderResourceView* LoadImageFileToSRV(ID3D11Device* a_device, const std::filesystem::path& a_path);

        std::array<ID3D11ShaderResourceView*, kCategoryCount> _plates{};
        bool _loaded{ false };
    };
}
