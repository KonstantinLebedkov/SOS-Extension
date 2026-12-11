#include "Armors.h"

#include "util.h"

#include <format>
#include <unordered_map>

namespace Armors {

	namespace {

		// ProcessArmors only runs once
		bool s_processed = false;
		std::mutex s_policyMutex;

		// Manual changes made through the menu. Key: "<plugin>|<editor ID>", value: true = revealing, false = concealing
		std::unordered_map<std::string, bool> s_overrides;

		// ===============================================================
		// SLOT 52
		// ===============================================================

		// Adds or removes slot 52 from a body armor according to its keywords. Armors with neither (or both)
		// keywords are concealing if their plugin is in the list, otherwise they are left as they are.
		// Returns true if the armor was changed.
		bool ApplySlot52Rules(RE::TESObjectARMO* a_armor, const Util::ModSet* a_concealingMods = nullptr) {

			if (!a_armor)
				return false;

			const SlotMask mask = Util::GetArmorSlots(a_armor);

			// Only body armors
			if ((mask & SLOT_32) == 0)
				return false;

			const bool hasSlot52 = (mask & SLOT_52) != 0;
			const bool revealing = Util::ArmorHasKeyword(a_armor, RevKW);
			const bool concealing = Util::ArmorHasKeyword(a_armor, ConKW);

			bool shouldHaveSlot52 = hasSlot52;

			if (revealing != concealing)
				shouldHaveSlot52 = concealing;
			else if (a_concealingMods) {
				const auto* file = a_armor->GetFile(0);
				if (file && Util::ModSetContains(*a_concealingMods, file->GetFilename()))
					shouldHaveSlot52 = true;
			}

			if (shouldHaveSlot52 == hasSlot52)
				return false;

			Util::SetArmorSlots(a_armor, shouldHaveSlot52 ? (mask | SLOT_52) : (mask & ~SLOT_52));
			return true;
		}

		// ===============================================================
		// OVERRIDES (SOS_ARMO_Override.JSON)
		// ===============================================================

		std::string MakeArmorKey(const RE::TESObjectARMO* a_armor) {

			if (!a_armor)
				return {};

			const std::string editorID = Util::GetEditorIDSafe(a_armor);
			const auto* file = a_armor->GetFile(0);
			if (editorID.empty() || !file)
				return {};

			return std::format("{}|{}", file->GetFilename(), editorID);
		}

		RE::TESObjectARMO* ResolveArmorKey(const std::string& a_key) {

			const auto separator = a_key.find('|');
			if (separator == std::string::npos)
				return nullptr;

			const std::string plugin = a_key.substr(0, separator);
			const std::string editorID = a_key.substr(separator + 1);

			auto* armor = RE::TESForm::LookupByEditorID<RE::TESObjectARMO>(editorID);
			if (!armor)
				return nullptr;

			// The editor ID has to belong to the plugin of the key
			const auto* file = armor->GetFile(0);
			return file && plugin == file->GetFilename() ? armor : nullptr;
		}

		bool SaveOverrides() {

			Json root = Json::object();
			root["armor_overrides"] = Json::object();

			for (const auto& [key, revealing] : s_overrides)
				root["armor_overrides"][key] = revealing;

			return Util::SaveJson(ARMOPath, root);
		}

		// Gives the armor the keyword of its override and takes the opposite one away
		void SetKeywords(RE::TESObjectARMO* a_armor, bool a_revealing) {

			if (auto* opposite = RE::TESForm::LookupByEditorID<RE::BGSKeyword>(a_revealing ? ConKW : RevKW))
				a_armor->RemoveKeyword(opposite);

			if (auto* keyword = RE::TESForm::LookupByEditorID<RE::BGSKeyword>(a_revealing ? RevKW : ConKW))
				a_armor->AddKeyword(keyword);
		}
	}

	bool SetOverride(RE::TESObjectARMO* a_armor, bool a_revealing) {

		std::lock_guard lock(s_policyMutex);
		const auto key = MakeArmorKey(a_armor);
		if (key.empty() || (Util::GetArmorSlots(a_armor) & SLOT_32) == 0 ||
		    !RE::TESForm::LookupByEditorID<RE::BGSKeyword>(a_revealing ? RevKW : ConKW))
			return false;

		const auto it = s_overrides.find(key);
		if (it == s_overrides.end() || it->second != a_revealing) {
			const auto previous = it == s_overrides.end() ? std::optional<bool>{} : std::optional{ it->second };
			s_overrides[key] = a_revealing;
			if (!SaveOverrides()) {
				if (previous)
					s_overrides[key] = *previous;
				else
					s_overrides.erase(key);
				return false;
			}
		}
		SetKeywords(a_armor, a_revealing);

		ApplySlot52Rules(a_armor);
		return true;
	}

	bool CanSetOverride(RE::TESObjectARMO* a_armor) {
		std::lock_guard lock(s_policyMutex);
		return a_armor && (Util::GetArmorSlots(a_armor) & SLOT_32) != 0 && !MakeArmorKey(a_armor).empty();
	}

	bool IsRevealing(RE::TESObjectARMO* a_armor) {

		std::lock_guard lock(s_policyMutex);
		if (!a_armor)
			return false;

		const SlotMask mask = Util::GetArmorSlots(a_armor);
		if ((mask & SLOT_32) == 0)
			return false;

		const bool revealingKeyword = Util::ArmorHasKeyword(a_armor, RevKW);
		const bool concealingKeyword = Util::ArmorHasKeyword(a_armor, ConKW);

		if (revealingKeyword != concealingKeyword)
			return revealingKeyword;

		// With no unambiguous keyword, the effective state is the slot mask after SOS processing.
		return (mask & SLOT_52) == 0;
	}

	void LoadOverrides() {

		std::lock_guard lock(s_policyMutex);
		s_overrides.clear();

		auto root = Util::LoadJson(ARMOPath);
		if (!root || !root->contains("armor_overrides"))
			return;

		for (auto& [key, value] : (*root)["armor_overrides"].items()) {
			if (value.is_boolean())
				s_overrides[key] = value.get<bool>();
		}

		SKSE::log::info("SOS: Loaded {} armor overrides from the JSON.", s_overrides.size());
	}

	void ApplyOverrides() {

		std::lock_guard lock(s_policyMutex);
		for (const auto& [key, revealing] : s_overrides) {
			if (auto* armor = ResolveArmorKey(key))
				SetKeywords(armor, revealing);
		}
	}

	void ClearOverrides() {

		std::lock_guard lock(s_policyMutex);
		s_overrides.clear();
	}

	void ProcessArmors() {

		std::lock_guard lock(s_policyMutex);
		if (s_processed)
			return;

		auto* dataHandler = RE::TESDataHandler::GetSingleton();
		if (!dataHandler)
			return;

		const auto concealingMods = Util::LoadModList(BlacklistPath, "Armor Blacklist");

		std::uint32_t count = 0;
		for (auto* armor : dataHandler->GetFormArray<RE::TESObjectARMO>()) {
			if (ApplySlot52Rules(armor, &concealingMods))
				++count;
		}

		s_processed = true;
		SKSE::log::info("SOS: Processed {} armors.", count);
	}

	void RemoveConcealing(RE::Actor* a_actor) {

		auto* equipManager = RE::ActorEquipManager::GetSingleton();
		if (!a_actor || !equipManager)
			return;

		auto* slot52Armor = Util::GetSlot52Armor(a_actor);
		if (slot52Armor && !Util::ArmorHasKeyword(slot52Armor, GenKW))
			equipManager->UnequipObject(a_actor, slot52Armor);

		for (auto* underwear : Util::GetWornArmorsWithKeyword(a_actor, UndwKW))
			equipManager->UnequipObject(a_actor, underwear);
	}
}
