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
	k.image = "StolperRecall/knob.png";
	k.default_value = 0.f;
	k.num_pos = NumSlots;
	return k;
}

constexpr MetaModule::Knob volt_knob(float x, float y, std::string_view name) {
	MetaModule::Knob k{};
	k.x_mm = x;
	k.y_mm = y;
	k.short_name = name;
	k.image = "StolperRecall/knob.png";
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
	static constexpr uint32_t width_hp = 12;
	static constexpr std::string_view png_filename{"StolperRecall/panel.png"};

	using enum MetaModule::Coords;

	static constexpr std::array<MetaModule::Element, 6> Elements{{
		// Append only: patches refer to knobs and jacks by their order
		StolperRecallPanel::slot_knob(30.48f, 52.f),
		StolperRecallPanel::volt_knob(16.f, 78.f, "Bank"),
		MetaModule::JackOutput{{{{16.f, 109.f, Center, "Bank CV"}, "StolperRecall/jack.png"}}},
		MetaModule::DynamicTextDisplay{
			{{{{4.5f, 14.f, TopLeft, "Screen", "", 52.f, 25.f}}}, "", "Default_14", Colors565::Orange}},
		StolperRecallPanel::volt_knob(44.96f, 78.f, "Shuffle"),
		MetaModule::JackOutput{{{{44.96f, 109.f, Center, "Shuffle CV"}, "StolperRecall/jack.png"}}},
	}};

	enum class Elem { SlotKnob, BankKnob, BankCvOut, Screen, ShuffleKnob, ShuffleCvOut };
};
