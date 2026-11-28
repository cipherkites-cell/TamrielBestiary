// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Serialization.h"
#include "BestiaryManager.h"

namespace TamrielBestiary
{
    void Serialization::Register()
    {
        auto* serde = SKSE::GetSerializationInterface();
        if (!serde) {
            SKSE::log::error("TamrielBestiary: Failed to obtain SKSE SerializationInterface.");
            return;
        }

        serde->SetUniqueID(kCosaveUniqueID);
        serde->SetSaveCallback(OnSave);
        serde->SetLoadCallback(OnLoad);
        serde->SetRevertCallback(OnRevert);

        SKSE::log::info("TamrielBestiary: Registered SKSE cosave serialization ('TMBT', v{}).", kCosaveVersion);
    }

    void Serialization::OnSave(SKSE::SerializationInterface* a_intfc)
    {
        if (!a_intfc) return;
        BestiaryManager::GetSingleton().SaveCosave(a_intfc);
    }

    void Serialization::OnLoad(SKSE::SerializationInterface* a_intfc)
    {
        if (!a_intfc) return;
        BestiaryManager::GetSingleton().LoadCosave(a_intfc);
    }

    void Serialization::OnRevert(SKSE::SerializationInterface*)
    {
        BestiaryManager::GetSingleton().ResetStateForRevert();
    }
}
