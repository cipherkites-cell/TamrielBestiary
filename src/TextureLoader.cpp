// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "TextureLoader.h"

namespace TamrielBestiary
{
    TextureLoader& TextureLoader::GetSingleton() noexcept
    {
        static TextureLoader instance;
        return instance;
    }

    ID3D11ShaderResourceView* TextureLoader::LoadImageFileToSRV(ID3D11Device* a_device, const std::filesystem::path& a_path)
    {
        if (!a_device || !std::filesystem::exists(a_path)) {
            return nullptr;
        }

        const HRESULT comHr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        const bool needUninit = SUCCEEDED(comHr);

        IWICImagingFactory* factory = nullptr;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICFormatConverter* converter = nullptr;
        ID3D11Texture2D* tex = nullptr;
        ID3D11ShaderResourceView* srv = nullptr;

        auto cleanup = [&]() {
            if (tex) tex->Release();
            if (converter) converter->Release();
            if (frame) frame->Release();
            if (decoder) decoder->Release();
            if (factory) factory->Release();
            if (needUninit) CoUninitialize();
        };

        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) || !factory) {
            cleanup();
            return nullptr;
        }

        const std::wstring wpath = a_path.wstring();
        if (FAILED(factory->CreateDecoderFromFilename(wpath.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) || !decoder) {
            cleanup();
            return nullptr;
        }

        if (FAILED(decoder->GetFrame(0, &frame)) || !frame) {
            cleanup();
            return nullptr;
        }

        UINT w = 0, h = 0;
        if (FAILED(frame->GetSize(&w, &h)) || w == 0 || h == 0 || w > 2048 || h > 2048) {
            cleanup();
            return nullptr;
        }

        if (FAILED(factory->CreateFormatConverter(&converter)) || !converter) {
            cleanup();
            return nullptr;
        }

        if (FAILED(converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
            cleanup();
            return nullptr;
        }

        const UINT stride = w * 4;
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>(stride) * h);
        if (FAILED(converter->CopyPixels(nullptr, stride, static_cast<UINT>(pixels.size()), pixels.data()))) {
            cleanup();
            return nullptr;
        }

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width              = w;
        desc.Height             = h;
        desc.MipLevels          = 1;
        desc.ArraySize          = 1;
        desc.Format             = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count   = 1;
        desc.Usage              = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags          = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA initData{};
        initData.pSysMem     = pixels.data();
        initData.SysMemPitch = stride;

        if (SUCCEEDED(a_device->CreateTexture2D(&desc, &initData, &tex)) && tex) {
            D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            srvDesc.Format                    = desc.Format;
            srvDesc.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
            srvDesc.Texture2D.MipLevels       = 1;
            srvDesc.Texture2D.MostDetailedMip = 0;
            a_device->CreateShaderResourceView(tex, &srvDesc, &srv);
        }

        cleanup();
        return srv;
    }

    void TextureLoader::LoadAllPlates(ID3D11Device* a_device)
    {
        if (_loaded || !a_device) return;
        _loaded = true;

        const auto artDir = std::filesystem::path("Data") / "SKSE" / "Plugins" / "TamrielBestiary" / "Art";
        int okCount = 0;
        for (std::size_t i = 0; i < kCategoryCount; ++i) {
            const auto cat = static_cast<CreatureCategory>(i);
            const auto path = artDir / GetCategoryPlateFile(cat);
            _plates[i] = LoadImageFileToSRV(a_device, path);
            if (_plates[i]) ++okCount;
        }
        SKSE::log::info("TamrielBestiary: Loaded {}/{} in-game DX11 illustrated parchment plates via WIC.", okCount, kCategoryCount);
    }

    ImTextureID TextureLoader::GetCategoryPlate(CreatureCategory a_cat) const noexcept
    {
        const auto idx = static_cast<std::size_t>(a_cat);
        if (idx >= kCategoryCount || !_plates[idx]) return static_cast<ImTextureID>(0);
        return reinterpret_cast<ImTextureID>(_plates[idx]);
    }
}
