#pragma once

#include "DataHandler.hpp"

#include "Core/Main.hpp"

//#include "Utils/MiscUtils.hpp"

namespace Events
{
	using namespace ModData;

	class MainEvent
	{
	public:
		// Initialization of hooks and template functions
		static void InstallHitHook()
		{
			SKSE::AllocTrampoline(1 << 8);
			auto& trampoline = SKSE::GetTrampoline();

			_CheckAddEffect = trampoline.write_call<5>(REL::RelocationID(33763, 34547).address() + REL::Relocate(0x4A3, 0x656, 0x427), CheckAddEffectTemplate);
			logger::info("CheckAddEffectTemplate hooked at address: 0x{:X}", _CheckAddEffect.address());
		}

	private:

		static void CheckAddEffectTemplate(RE::ActiveEffect* a_this, float a_power, bool a_onlyHostile)
		{
			ModCore::Main::Process(a_this);

			_CheckAddEffect(a_this, a_power, a_onlyHostile);
		}
		static inline REL::Relocation<decltype(CheckAddEffectTemplate)> _CheckAddEffect;
	};
};
