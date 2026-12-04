// Which of PCSX2's controller slots each player is in, without the multitap
// and with it in port 1, and the pad settings PCSX2 is given for that. The one
// table both sides of the wire go by: the host's pads, guitars, settings and
// motors (CabinetPS2Pad.cpp, CabinetPS2Bridge.cpp, CabinetPS2Host.cpp), and
// the frontend's rumble and its self-test (frontend/src/ps2.cpp). No PCSX2 in
// it, so the frontend can include it.
//
// PCSX2's UNIFIED SLOTS (SIO/Sio.cpp, sioConvertPortAndSlotToPad, at our pin
// v2.8.2): 0 and 1 are ports 1 and 2; 2 to 4 are port 1's multitap B to D; 5
// to 7 are port 2's. Slots 2 to 7 are forced NotConnected while their tap is
// off (Pad::LoadConfig).
//
// - WITHOUT THE TAP: players 1 and 2 in slots 0 and 1, exactly as before
//   four players (frontend/src/multitap.h). Players 3 and 4 have no slot.
// - WITH THE TAP IN PORT 1 ([Pad] MultitapPort1): players 1 to 4 in its A to
//   D, slots 0, 2, 3, 4, and port 2 (slot 1) empty, as a PlayStation 2 with
//   one multitap in port 1 and nothing in port 2.

#pragma once

#include <string>
#include <vector>

namespace CabinetPS2
{
	constexpr unsigned kPlayers = 4;
	constexpr unsigned kSlots = 8;
	constexpr unsigned kNoSlot = kSlots;

	// How many players the game hears: 2, or 4 with the tap.
	constexpr unsigned PlayerCount(bool multitap)
	{
		return multitap ? 4u : 2u;
	}

	// Player `player`'s unified slot (0 is player 1), or kNoSlot.
	constexpr unsigned SlotOf(unsigned player, bool multitap)
	{
		constexpr unsigned plain[kPlayers] = {0, 1, kNoSlot, kNoSlot};
		constexpr unsigned tapped[kPlayers] = {0, 2, 3, 4};
		return player >= kPlayers ? kNoSlot : multitap ? tapped[player] : plain[player];
	}

	// One pad setting: `text` for a string, or `flag` for a boolean.
	struct PadSetting
	{
		std::string section;
		std::string key;
		bool boolean = false;
		std::string text;
		bool flag = false;
	};

	// THE PAD SETTINGS FOR A GAME, laid over PCSX2's defaults, which leave
	// the tap off, slot 0 a DualShock 2 and every other slot NotConnected.
	// Each player's slot is a DualShock 2 in analog mode, or the guitar when
	// that player holds one (`guitarType`, PCSX2's name for it). With the tap,
	// [Pad] MultitapPort1 is on and port 2 NotConnected (`noneType`). Without
	// it, these are the settings of before four players, key for key.
	inline std::vector<PadSetting> PadSettings(
		bool multitap, const bool guitar[kPlayers], const std::string& guitarType, const std::string& noneType)
	{
		std::vector<PadSetting> out;
		auto text = [&out](const std::string& section, const char* key, const std::string& value) {
			PadSetting s;
			s.section = section;
			s.key = key;
			s.text = value;
			out.push_back(s);
		};
		auto flag = [&out](const std::string& section, const char* key, bool value) {
			PadSetting s;
			s.section = section;
			s.key = key;
			s.boolean = true;
			s.flag = value;
			out.push_back(s);
		};
		if (multitap)
			flag("Pad", "MultitapPort1", true);
		for (unsigned player = 0; player < PlayerCount(multitap); player++)
		{
			const std::string section = "Pad" + std::to_string(SlotOf(player, multitap) + 1);
			if (guitar[player])
			{
				text(section, "Type", guitarType);
				continue;
			}
			text(section, "Type", "DualShock2");
			flag(section, "AnalogLight", true);
			flag(section, "AnalogAuto", true);
		}
		if (multitap)
			text("Pad2", "Type", noneType);
		return out;
	}
} // namespace CabinetPS2
