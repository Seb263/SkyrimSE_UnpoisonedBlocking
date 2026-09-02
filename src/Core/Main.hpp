#pragma once

#include "DataHandler.hpp"
#include "SettingsIni.hpp"

#include "Utils/MiscUtils.hpp"

namespace ModCore
{
	class Main
	{
	public:

		static void Process(RE::ActiveEffect* activeEffect)
		{
			if (!activeEffect || !activeEffect->spell || !activeEffect->target || !activeEffect->caster) return;
			if (!SettingsIni::bEnabled) return;

			const bool isPoison = activeEffect->spell->IsPoison();
			const bool isDisease = (activeEffect->spell->GetSpellType() == RE::MagicSystem::SpellType::kDisease);
			if (!isPoison && !isDisease) return;

			auto* victim = skyrim_cast<RE::Actor*>(activeEffect->target);
			auto* attacker = MiscUtils::ResolveHandle<RE::Actor>(activeEffect->caster);
			if (!victim || !attacker) return;

			const float headingAngle = victim->GetHeadingAngle(attacker->GetPosition(), true);
			if (!victim->IsBlocking() || headingAngle > SettingsIni::fMaxBlockingAngle) return;

			if (isPoison) {
				if (activeEffect->source) { // Melee
					if (!SettingsIni::bBlockWeaponPoison) return;
					auto* weapon = activeEffect->source->As<RE::TESObjectWEAP>();
					if (!weapon || !weapon->IsMelee()) return;
					if (!SettingsIni::bConsumePoisonOnBlock) RestoreWeaponPoisonDose(attacker, weapon);
				} else { // Arrow
					if (!SettingsIni::bBlockArrowPoison) return;
				}
			} else if (isDisease) {
				if (!SettingsIni::bBlockDisease) return;
			}

			activeEffect->magnitude = 0.0f;
			activeEffect->flags.set(RE::ActiveEffect::Flag::kDispelled);
			activeEffect->flags.set(RE::ActiveEffect::Flag::kInactive);
			if (victim->IsPlayerRef()) activeEffect->target = attacker->AsMagicTarget();

			TRACE("<\"{}\" [REF:{:08X}]> parried <\"{}\" [REF:{:08X}]> poison attack",
				victim->GetName(), victim->formID, attacker->GetName(), attacker->formID);
		}

	private:

		static bool IsLeftAttack(RE::Actor* attacker)
		{
			if (!attacker) return false;
			
			auto* aiProcess = attacker->GetActorRuntimeData().currentProcess;
			
			if (!aiProcess || !aiProcess->high || !aiProcess->high->attackData) return false;
			return aiProcess->high->attackData->IsLeftAttack();
		}

		static bool RestoreWeaponPoisonDose(RE::Actor* attacker, RE::TESObjectWEAP* weapon)
		{
			if (!attacker || !weapon) return false;

			const bool isLeft = IsLeftAttack(attacker);

			auto* entry = attacker->GetEquippedEntryData(isLeft);
			if (!entry || entry->object != weapon) { // Fallback
				entry = attacker->GetEquippedEntryData(!isLeft);
				if (!entry || entry->object != weapon) return false;
			}

			if (auto* xPoison = GetEquippedWeaponPoison(attacker, isLeft)) {
				if (xPoison->poison) {
					xPoison->count += 1;
					return true;
				}
			}

			return false;
		}

		static RE::ExtraPoison* GetEquippedWeaponPoison(RE::Actor* actor, const bool leftHand)
		{
			auto* equippedEntryData = actor->GetEquippedEntryData(leftHand);
			if (!equippedEntryData || !equippedEntryData->extraLists) return nullptr;

			for (const auto& xList : *equippedEntryData->extraLists) {
				if (!xList) continue;

				auto* xPoison = xList->GetByType<RE::ExtraPoison>();
				if (xPoison) return xPoison;
			}

			return nullptr;
		}
	};
};
