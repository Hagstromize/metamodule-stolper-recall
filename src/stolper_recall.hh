#pragma once
#include "CoreModules/CoreHelper.hh"
#include "CoreModules/CoreProcessor.hh"
#include "CoreModules/context_menu.hh"
#include "midi/midi_in.hh"
#include "stolper_recall_info.hh"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

// 16 slots with two voltages each (bank, shuffle). Program Change n selects slot n and
// outputs its voltages. The knobs always edit the selected slot: nothing to store by hand.
class StolperRecallModule : public CoreProcessor, MetaModule::CoreHelper<StolperRecallInfo> {
	using enum StolperRecallInfo::Elem;

	static constexpr unsigned NumSlots = StolperRecallPanel::NumSlots;
	static constexpr float MaxVolts = StolperRecallPanel::MaxVolts;
	static constexpr int Steps = 1000; // 5 mV per step
	static constexpr int AnyChannel = -1;

public:
	void update() override {
		MetaModule::MidiMessage msg;
		while (midi_in_.pop_message(&msg)) {
			if (!msg.is_command<MetaModule::MidiCommand::ProgramChange>())
				continue;
			if (pc_channel_ != AnyChannel && int(msg.status.channel) != pc_channel_)
				continue;
			last_pc_ = msg.pcval();
			if (last_pc_ < int(NumSlots))
				slot_ = last_pc_;
		}
		if (hold_knobs_)
			hold_knobs_--;
	}

	void set_samplerate(float sr) override {
		hold_time_ = unsigned(sr * 0.3f);
	}

	void set_param(int id, float val) override {
		// After load_state() the host also restores the knobs, in any order.
		// The state already holds everything, so those must not touch the slots.
		if (hold_knobs_)
			return;
		if (id == param_idx<SlotKnob>)
			slot_ = to_step(val, NumSlots - 1);
		else if (id == param_idx<BankKnob>)
			bank_[slot_] = to_step(val, Steps);
		else if (id == param_idx<ShuffleKnob>)
			shuffle_[slot_] = to_step(val, Steps);
	}

	float get_param(int id) const override {
		if (id == param_idx<SlotKnob>)
			return float(slot_) / float(NumSlots - 1);
		if (id == param_idx<BankKnob>)
			return float(bank_[slot_]) / float(Steps);
		if (id == param_idx<ShuffleKnob>)
			return float(shuffle_[slot_]) / float(Steps);
		return 0.f;
	}

	void set_input(int, float) override {
	}

	float get_output(int id) const override {
		if (id == output_idx<BankCvOut>)
			return MaxVolts * float(bank_[slot_]) / float(Steps);
		if (id == output_idx<ShuffleCvOut>)
			return MaxVolts * float(shuffle_[slot_]) / float(Steps);
		return 0.f;
	}

	size_t get_display_text(int id, std::span<char> text) override {
		if (id != display_idx<Screen> || text.empty())
			return 0;
		char pc[12] = "--";
		if (last_pc_ >= 0)
			std::snprintf(pc, sizeof pc, "%d", last_pc_ + 1);
		const int b = bank_[slot_] * int(MaxVolts * 100) / Steps; // in 1/100 V
		const int s = shuffle_[slot_] * int(MaxVolts * 100) / Steps;
		char buf[64];
		const int n = std::snprintf(
			buf, sizeof buf, "Slot %u  PC %s\nBank %d.%02d V\nShuf %d.%02d V", slot_ + 1, pc, b / 100, b % 100, s / 100, s % 100);
		return n > 0 ? MetaModule::copy_text({buf, std::min(size_t(n), sizeof buf - 1)}, text) : 0;
	}

	// State: "SR3 <pc channel> <slot> <16 bank values> <16 shuffle values>"
	// Version 0.2.0 wrote "SR2" without the shuffle values.
	std::string save_state() override {
		std::string s = "SR3 " + std::to_string(pc_channel_) + " " + std::to_string(slot_);
		for (int v : bank_)
			s += " " + std::to_string(v);
		for (int v : shuffle_)
			s += " " + std::to_string(v);
		return s;
	}

	void load_state(std::string_view text) override {
		pc_channel_ = AnyChannel;
		slot_ = 0;
		last_pc_ = -1;
		bank_ = {};
		shuffle_ = {};
		hold_knobs_ = 0;

		std::array<int, 2 + 2 * NumSlots> f{};
		const bool ok = text.substr(0, 3) == "SR3" ? parse(text, f, f.size()) :
						text.substr(0, 3) == "SR2" ? parse(text, f, 2 + NumSlots) :
													 false;
		if (!ok)
			return;
		pc_channel_ = f[0] >= 0 && f[0] < 16 ? f[0] : AnyChannel;
		slot_ = unsigned(std::clamp(f[1], 0, int(NumSlots) - 1));
		for (unsigned i = 0; i < NumSlots; i++) {
			bank_[i] = std::clamp(f[2 + i], 0, Steps);
			shuffle_[i] = std::clamp(f[2 + NumSlots + i], 0, Steps); // stays 0 for SR2
		}
		hold_knobs_ = hold_time_;
	}

	std::vector<MetaModule::ContextMenuItem> menu_items() {
		return {{.type = MetaModule::ContextMenuItem::Type::Action,
				 .name = "PC channel",
				 .value_text = pc_channel_ < 0 ? "Any" : std::to_string(pc_channel_ + 1)}};
	}

	void menu_changed(unsigned index, float) {
		if (index == 0)
			pc_channel_ = pc_channel_ >= 15 ? AnyChannel : pc_channel_ + 1;
	}

private:
	static unsigned to_step(float val, unsigned max) {
		return unsigned(std::lround(std::clamp(val, 0.f, 1.f) * float(max)));
	}

	// True only if the text is complete and holds exactly `count` numbers after the 3-letter tag
	template<size_t N>
	static bool parse(std::string_view t, std::array<int, N> &out, size_t count) {
		size_t i = 3;
		for (size_t k = 0; k < count; k++) {
			auto &v = out[k];
			if (i >= t.size() || t[i++] != ' ')
				return false;
			const bool neg = i < t.size() && t[i] == '-';
			i += neg;
			int digits = 0;
			for (v = 0; i < t.size() && t[i] >= '0' && t[i] <= '9' && digits < 6; digits++)
				v = v * 10 + (t[i++] - '0');
			if (!digits)
				return false;
			if (neg)
				v = -v;
		}
		return i == t.size();
	}

	MetaModule::MidiInput midi_in_;
	std::array<int, NumSlots> bank_{};	  // 0..Steps
	std::array<int, NumSlots> shuffle_{}; // 0..Steps
	unsigned slot_ = 0;
	int pc_channel_ = AnyChannel;
	int last_pc_ = -1;
	unsigned hold_time_ = 14400;
	unsigned hold_knobs_ = 0;
};
