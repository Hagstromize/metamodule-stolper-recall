#pragma once
#include "CoreModules/elements/element_info.hh"
#include <array>

// Constexpr helpers must be complete before the info class uses them
namespace StolperRecallPanel
{

inline constexpr unsigned NumSlots = 16;
inline constexpr float MaxVolts = 5.f;

constexpr MetaModule::KnobSnapped slot_knob(float x, float y) {
	MetaModule::KnobSnapped k{};
	k.x_mm = x;
	k.y_mm = y;
	k.short_name = "Slot";
	k.image = "StolperRecall/knob_big.png";
	k.default_value = 0.f;
	k.num_pos = NumSlots;
	return k;
}

constexpr MetaModule::Knob volt_knob(float x, float y, std::string_view name) {
	MetaModule::Knob k{};
	k.x_mm = x;
	k.y_mm = y;
	k.short_name = name;
	k.image = "StolperRecall/knob_big.png";
	k.default_value = 0.f;
	k.display_mult = MaxVolts;
	k.display_precision = 2;
	k.units = "V";
	return k;
}

} // namespace StolperRecallPanel

struct StolperRecallInfo : MetaModule::ModuleInfoBase {
	static constexpr std::string_view slug{"StolperRecall"};
	static constexpr std::string_view description{"Bank and shuffle CV for Stolperbeats, recalled by Program Change"};
	static constexpr uint32_t width_hp = 16;
	static constexpr std::string_view png_filename{"StolperRecall/panel_16hp.png"};

	using enum MetaModule::Coords;

	static constexpr std::array<MetaModule::Element, 6> Elements{{
		// Append only: patches refer to knobs and jacks by their order
		StolperRecallPanel::slot_knob(40.69f, 50.86f),
		StolperRecallPanel::volt_knob(20.35f, 80.31f, "Bank"),
		MetaModule::JackOutput{{{{20.35f, 109.76f, Center, "Bank CV"}, "StolperRecall/jack_big.png"}}},
		MetaModule::DynamicTextDisplay{
			{{{{6.42f, 11.78f, TopLeft, "Screen", "", 68.53f, 25.70f}}}, "", "Default_14", Colors565::Orange}},
		StolperRecallPanel::volt_knob(61.04f, 80.31f, "Shuffle"),
		MetaModule::JackOutput{{{{61.04f, 109.76f, Center, "Shuffle CV"}, "StolperRecall/jack_big.png"}}},
	}};

	enum class Elem { SlotKnob, BankKnob, BankCvOut, Screen, ShuffleKnob, ShuffleCvOut };
};
