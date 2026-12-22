#pragma once
#include "CoreModules/elements/element_info.hh"
#include "recall_engine.hh"
#include <array>

// Constexpr helpers must be complete before the info class uses them
namespace StolperRecallPanel
{

constexpr MetaModule::KnobSnapped
snapped(float x, float y, std::string_view name, unsigned num_pos, bool with_off) {
	constexpr std::array<const char *, 25> names{"Off", "1",  "2",	"3",  "4",	"5",  "6",	"7",  "8",
												 "9",	"10", "11", "12", "13", "14", "15", "16", "17",
												 "18",	"19", "20", "21", "22", "23", "24"};
	MetaModule::KnobSnapped k{};
	k.x_mm = x;
	k.y_mm = y;
	k.short_name = name;
	k.image = "StolperRecall/knob.png";
	k.default_value = 0.f;
	k.num_pos = num_pos;
	if (with_off) {
		for (unsigned i = 0; i < num_pos && i < names.size(); i++)
			k.pos_names[i] = names[i];
	}
	return k;
}

constexpr MetaModule::Knob bank_knob(float x, float y) {
	MetaModule::Knob k{};
	k.x_mm = x;
	k.y_mm = y;
	k.short_name = "Bank CV";
	k.image = "StolperRecall/knob.png";
	k.default_value = 0.f;
	k.display_mult = 5.f;
	k.display_precision = 2;
	k.units = "V";
	return k;
}

constexpr MetaModule::MomentaryButton button(float x, float y, std::string_view name) {
	MetaModule::MomentaryButton b{};
	b.x_mm = x;
	b.y_mm = y;
	b.short_name = name;
	b.image = "StolperRecall/button.png";
	b.pressed_image = "StolperRecall/button_pressed.png";
	return b;
}

} // namespace StolperRecallPanel

struct StolperRecallInfo : MetaModule::ModuleInfoBase {
	static constexpr std::string_view slug{"StolperRecall"};
	static constexpr std::string_view description{"Program Change preset recall for Stolperbeats"};
	static constexpr uint32_t width_hp = 16;
	static constexpr std::string_view png_filename{"StolperRecall/panel.png"};

	using enum MetaModule::Coords;

	static constexpr std::array<MetaModule::Element, 17> Elements{{
		StolperRecallPanel::snapped(12.f, 44.f, "Slot", StolperRecall::NumSlots, false),
		StolperRecallPanel::snapped(12.f, 66.f, "Kick", 25, true),
		StolperRecallPanel::snapped(31.f, 66.f, "Snare", 25, true),
		StolperRecallPanel::snapped(50.f, 66.f, "Hihat 1", 25, true),
		StolperRecallPanel::snapped(69.f, 66.f, "Hihat 2", 25, true),
		StolperRecallPanel::snapped(12.f, 87.f, "Perc 1", 25, true),
		StolperRecallPanel::snapped(31.f, 87.f, "Perc 2", 25, true),
		StolperRecallPanel::snapped(50.f, 87.f, "Shuffle", 8, true),
		StolperRecallPanel::snapped(69.f, 87.f, "Feeling", 17, true),
		StolperRecallPanel::bank_knob(69.f, 44.f),
		StolperRecallPanel::button(31.f, 44.f, "Recall"),
		StolperRecallPanel::button(50.f, 44.f, "Store"),
		MetaModule::JackInput{{{{12.f, 111.f, Center, "Recall Trig"}, "StolperRecall/jack.png"}}},
		MetaModule::JackInput{{{{31.f, 111.f, Center, "Slot CV"}, "StolperRecall/jack.png"}}},
		MetaModule::JackOutput{{{{69.f, 111.f, Center, "Bank CV"}, "StolperRecall/jack.png"}}},
		MetaModule::MonoLight{{{{50.f, 111.f, Center, "MIDI"}, "StolperRecall/led.png"}}, Colors565::Orange},
		MetaModule::DynamicTextDisplay{{{{{5.f, 13.f, TopLeft, "Screen", "", 71.f, 20.f}}},
										"",
										"Default_14",
										Colors565::Orange}},
	}};

	enum class Elem {
		SlotKnob,
		KickKnob,
		SnareKnob,
		Hihat1Knob,
		Hihat2Knob,
		Perc1Knob,
		Perc2Knob,
		ShuffleKnob,
		FeelingKnob,
		BankKnob,
		RecallButton,
		StoreButton,
		RecallTrigIn,
		SlotCvIn,
		BankCvOut,
		MidiLight,
		Screen,
	};
};
