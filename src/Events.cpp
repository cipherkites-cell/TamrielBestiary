// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielBestiary Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Events.h"
#include "BestiaryManager.h"
#include "Config.h"
#include "OverlayRenderer.h"

namespace TamrielBestiary
{
    Events* Events::GetSingleton() noexcept
    {
        static Events instance;
        return &instance;
    }

    void Events::Register()
    {
        auto* sink = GetSingleton();
        if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
            holder->AddEventSink<RE::TESDeathEvent>(sink);
            holder->AddEventSink<RE::TESCombatEvent>(sink);
            holder->AddEventSink<RE::TESCellFullyLoadedEvent>(sink);
        }
        if (auto* ui = RE::UI::GetSingleton()) {
            ui->AddEventSink<RE::MenuOpenCloseEvent>(sink);
        }
        SKSE::log::info("TamrielBestiary: Registered death, combat, cell-load, and menu event sinks (zero game hooks).");
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESDeathEvent* a_event,
        RE::BSTEventSource<RE::TESDeathEvent>*)
    {
        if (!a_event || !a_event->dead || !a_event->actorDying) {
            return RE::BSEventNotifyControl::kContinue;
        }
        auto* victim = a_event->actorDying->As<RE::Actor>();
        auto* killer = a_event->actorKiller ? a_event->actorKiller->As<RE::Actor>() : nullptr;
        if (victim) {
            BestiaryManager::GetSingleton().OnActorKilled(victim, killer);
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESCombatEvent* a_event,
        RE::BSTEventSource<RE::TESCombatEvent>*)
    {
        if (!a_event || !a_event->actor) {
            return RE::BSEventNotifyControl::kContinue;
        }

        auto* actor  = a_event->actor->As<RE::Actor>();
        auto* target = a_event->targetActor ? a_event->targetActor->As<RE::Actor>() : nullptr;
        const bool entering = (a_event->newState != RE::ACTOR_COMBAT_STATE::kNone);

        if (actor && (actor->IsPlayerRef() || (target && target->IsPlayerRef()))) {
            BestiaryManager::GetSingleton().OnCombatStateChanged(actor, target, entering);
            if (entering && Config::GetSingleton().enabled && Config::GetSingleton().showTargetHudCard) {
                OverlayRenderer::GetSingleton().EnsureOverlayReadyForHud();
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::TESCellFullyLoadedEvent* a_event,
        RE::BSTEventSource<RE::TESCellFullyLoadedEvent>*)
    {
        if (!a_event) return RE::BSEventNotifyControl::kContinue;
        if (Config::GetSingleton().enabled && Config::GetSingleton().showTargetHudCard) {
            OverlayRenderer::GetSingleton().EnsureOverlayReadyForHud();
        }
        if (auto* tasks = SKSE::GetTaskInterface()) {
            tasks->AddTask([]() {
                BestiaryManager::GetSingleton().ClearCombatEdgeIfNotFighting();
            });
        }
        return RE::BSEventNotifyControl::kContinue;
    }

    RE::BSEventNotifyControl Events::ProcessEvent(
        const RE::MenuOpenCloseEvent* a_event,
        RE::BSTEventSource<RE::MenuOpenCloseEvent>*)
    {
        if (!a_event) return RE::BSEventNotifyControl::kContinue;

        if (a_event->menuName == RE::MainMenu::MENU_NAME && a_event->opening) {
            if (OverlayRenderer::GetSingleton().IsOpen()) {
                OverlayRenderer::GetSingleton().SetOpen(false);
            }
        }
        return RE::BSEventNotifyControl::kContinue;
    }
}
